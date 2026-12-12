#pragma once
// Authoritative two-courier expedition. Never loads or writes user profiles.
namespace { namespace party {
constexpr int Rooms=8;
enum class Mode {Race,Coop};
struct Match {
  std::array<std::unique_ptr<AdventureSession>,2> players;
  std::array<bool,2> connected{},ready{};
  std::array<int,2> progress{};
  std::array<bool,2> pursuit_vote{},rescue{};
  bool pursuit=false;
  int room_count()const{return pursuit?6:Rooms;}
  std::array<double,2> finish{-1,-1};
  Mode mode;
  uint32_t seed;
  int district;
  double clock=0,countdown=3,room_clock=0,exit_wait=0;
  bool started=false,ended=false,forfeit=false;
  double disconnected_for=0;int forfeit_winner=-1;
  explicit Match(Mode m,uint32_t s,int d=0):mode(m),seed(s),district(std::clamp(d,0,5)) {
    iceberg::SessionOptions o;o.no_save=true;o.mute=true;o.seed=s;o.seed_override=true;
    for(auto &p:players){p=std::make_unique<AdventureSession>(o,std::filesystem::path{});p->profile.language=iceberg::Language::English;}
    load(0);load(1);
  }
  void load(int i) {
    auto &p=*players[i];p.mode=iceberg::Mode::Endless;p.district=(district+progress[i])%6;p.stage=2;
    p.room=progress[i];p.run_seed=seed;p.run_seconds=clock;
    if(pursuit) {
      // Both players get identical mechanisms at their own room entry time.
      p.chase=true;
      p.load_tour_scene(int(iceberg::CircuitStart)+p.district);
      p.state.blackout.moving=true;
      p.state.parcel={};
      p.state.multiplayer=true;
      p.profile.pause_on_focus_loss=false;
      rescue[i]=mode==Mode::Coop;
      return;
    }
    // Stable selection includes all biome templates, with no adjacent repeat.
    const int id=p.district*12+int((iceberg::mix(seed)%12+unsigned(progress[i])*5)%12);
    p.grid=verified_room(id,iceberg::mix(seed+unsigned(progress[i])),p.district);
    p.state=new_state(p.grid);p.state.menu=false;p.state.multiplayer=true;
    p.profile.pause_on_focus_loss=false;p.stepper={};
    update_camera(p.state,p.grid,p.last_columns,std::max(1,p.last_rows-7),2,10);p.sync_view();
  }
  bool same_room()const{return progress[0]==progress[1];}
  void step(std::array<Controls,2> controls,double dt=1./120) {
    dt=clamp(dt,0.,1./30);
    if(ended)return;
    if(!started) {
      for(int i=0;i<2;++i)if(connected[i]) {
        const auto &c=controls[i];
        if(c.confirm||c.interact||c.dash_pressed) {
          if(pursuit_vote[i]!=c.dash_pressed)countdown=3.;
          pursuit_vote[i]=c.dash_pressed;
          ready[i]=true;
        }
      }
      if(connected[0]&&connected[1]&&ready[0]&&ready[1]&&pursuit_vote[0]==pursuit_vote[1]) {
        countdown=std::max(0.,countdown-dt);
        if(countdown<=0.) {
          started=true;
          pursuit=pursuit_vote[0];
          if(pursuit){load(0);load(1);}
        }
      }
      return;
    }
    // Disconnection suspends the whole match; reconnect keeps the same state.
    if(!connected[0]||!connected[1]) {
      disconnected_for+=dt;
      if(disconnected_for>=30){ended=forfeit=true;forfeit_winner=finish[0]>=0?0:finish[1]>=0?1:connected[0]?0:connected[1]?1:-1;}
      return;
    }
    disconnected_for=0;
    clock+=dt;room_clock+=dt;
    if(pursuit&&mode==Mode::Coop) {
      for(int i=0;i<2;++i) {
        auto &partner=players[1-i]->state;
        if(controls[i].interact&&rescue[i]&&!partner.won) {
          partner.blackout.relief+=8.;
          rescue[i]=false;
        }
      }
    }
    if(mode==Mode::Coop&&same_room()) {
      const uint64_t switches=players[0]->grid.switch_flags|players[1]->grid.switch_flags;
      for(size_t n=0;n<std::min(players[0]->state.platform_armed_at.size(),players[1]->state.platform_armed_at.size());++n) {
        const double a=players[0]->state.platform_armed_at[n],b=players[1]->state.platform_armed_at[n];
        const double shared=a==0.?b:b==0.?a:std::min(a,b);
        for(auto &p:players)p->state.platform_armed_at[n]=shared;
      }
      const int checkpoint=std::max(players[0]->state.checkpoint,players[1]->state.checkpoint);
      for(auto &p:players){
        const auto newly_on=switches&~p->grid.switch_flags;
        for(auto &bridge:p->grid.growth)if(newly_on&bridge.flag)bridge.amount=0;
        p->grid.switch_flags=switches;p->state.checkpoint=checkpoint;
      }
      for(size_t n=0;n<std::min(players[0]->state.collected.size(),players[1]->state.collected.size());++n)
        if(players[0]->state.collected[n]||players[1]->state.collected[n])for(auto &p:players) {
          if(pursuit&&!p->state.collected[n])p->state.blackout.relief+=2.5;
          p->state.collected[n]=true;
        }
    }
    for(int i=0;i<2;++i) {
      if(finish[i]>=0)continue;
      auto &p=*players[i];auto c=controls[i];
      // A match cannot enter campaign menus, save slots, secret rooms or restart its route.
      c.menu_request=c.new_run=c.next_seed=c.quit=false;c.select_level=0;c.language=false;
      // The quest book belongs to the solo profile, not the temporary match.
      c.journal=false;
      if(p.state.won)continue;
      // A local overlay cannot freeze a timed race or desynchronise a shared lift.
      if(pursuit)c.pause=c.map=c.inspect=c.interact=false;
      const int deaths=p.state.deaths;
      p.tick(c,dt,true,p.last_columns,p.last_rows,2);
      if(pursuit&&p.state.deaths!=deaths) {
        const auto reset=[&](int slot) {
          load(slot);
          players[slot]->state.deaths=deaths+1;
        };
        reset(i);
        if(mode==Mode::Coop) {
          reset(1-i);
          room_clock=exit_wait=0.;
          return;
        }
      }
      if(!pursuit)p.state.elapsed=room_clock;
    }
    if(mode==Mode::Race) {
      for(int i=0;i<2;++i)if(finish[i]<0&&players[i]->state.won) {
        if(++progress[i]>=room_count())finish[i]=clock;else load(i);
      }
      ended=finish[0]>=0&&finish[1]>=0;
    } else if(players[0]->state.won&&players[1]->state.won) {
      exit_wait+=dt;
      if(exit_wait>=.6){exit_wait=0;room_clock=0;for(int i=0;i<2;++i)++progress[i];
        if(progress[0]>=room_count()){finish={clock,clock};ended=true;}else{load(0);load(1);}}
    } else exit_wait=0;
  }
  const GameState *partner(int i)const {
    return connected[1-i]&&same_room()&&finish[1-i]<0 ? &players[1-i]->state : nullptr;
  }
  void header(CellFrame &frame,int slot,const std::string &code)const {
    const int cols=int(frame.front().size());
    const bool en=players[slot]->profile.language==iceberg::Language::English;
    constexpr uint32_t amber=0xffce81,cyan=0x70dae3;
    for(int y=0;y<3;++y)for(auto &cell:frame[y])
      cell={" ",Color::Text,false,false,0,0,y==0?0x192f41u:0x101923u};
    auto label=[&](int row,int x,const std::string &text,uint32_t ink){
      for(size_t n=0;n<text.size()&&x<cols-1;++x) {
        const unsigned char b=text[n];
        const size_t length=b<128?1:b<224?2:b<240?3:4;
        auto &cell=frame[row][x];
        cell.glyph=text.substr(n,length);cell.rgb=ink;cell.bold=row!=2;n+=length;
      }
    };
    label(0,1,(cols>=40?(en?"ROOM ":"POKÓJ "):"#")+code,0xf1ede3);
    // Keep the local courier on the left in both views. One stop per room.
    for(int lane=0;lane<2;++lane) {
      const int i=lane?1-slot:slot,x=cols-24+lane*12;
      const uint32_t ink=!connected[i]?0x77919e:lane?cyan:amber;
      label(0,x,"P"+std::to_string(i+1),ink);
      for(int n=0;n<room_count();++n) {
        auto &pip=frame[0][x+3+n];
        pip.glyph=n<progress[i]?"▪":n==progress[i]?"◆":"·";
        pip.rgb=n<=progress[i]?ink:0x829eae;
      }
    }
    label(1,1,status(slot),amber);
    if(pursuit&&frame.size()>=20) {
      // The solo control strip offers overlays that timed matches disable.
      const int bottom=int(frame.size())-3;
      for(int y=bottom;y<bottom+3;++y)
        for(auto &cell:frame[y])cell={" ",Color::Text,false,false,0,0,0x101923};
      if(ended&&!forfeit&&mode==Mode::Race) {
        for(int i=0;i<2;++i)
          label(bottom+i,1,"P"+std::to_string(i+1)+"  "+format_time(finish[i])+"s",i==slot?amber:cyan);
      } else if(!ended) {
        label(bottom,1,en?"A/D move · SPACE jump · X dash":"A/D ruch · SPACJA skok · X zryw",0xc8dbe2);
        label(bottom+1,1,en?"R retry · M leave · U sound":"R ponów · M wyjdź · U dźwięk",0xc8dbe2);
        if(!players[slot]->state.won)
          label(bottom+2,1,players[slot]->state.adventure.notice,amber);
      }
    }
    if(ended)label(2,1,"M  Menu",0xc8dbe2);
    else if(!started)label(2,1,en?"ENTER classic · X blackout":"ENTER klasyk · X ucieczka",cyan);
    else if(pursuit) {
      const auto &s=players[slot]->state;
      auto line=std::to_string(s.sweets_count())+"/2 ◆  ";
      if(mode==Mode::Coop&&rescue[slot])line+=en?"E push back for partner":"E pomóż partnerowi";
      else if(mode==Mode::Coop)line+=en?"Rescue used":"Pomoc użyta";
      else line+=en?"Reach the gate":"Dotrzyj do bramy";
      label(2,1,line,cyan);
    }
    else label(2,1,en?"P  Pause    M  Leave":"P  Pauza    M  Wyjdź",0xc8dbe2);
  }
  static std::string format_time(double seconds){std::ostringstream out;out<<std::fixed<<std::setprecision(2)<<seconds;return out.str();}
  std::string status(int i)const {
    const auto t=[&](const char *pl,const char *en){return std::string(players[i]->profile.language==iceberg::Language::English?en:pl);};
    if(forfeit)return mode==Mode::Coop?t("Partner opuścił wyprawę. M: menu","Partner left the expedition. M: menu"):
      forfeit_winner==i?t("WYGRANA — partner opuścił wyścig","YOU WIN — partner left the race"):t("Wyścig przerwany","Race interrupted");
    if(!connected[1-i])return t("Oczekiwanie na kuriera ","Waiting for courier ")+std::to_string(2-i);
    if(!started) {
      if(ready[0]&&ready[1]&&pursuit_vote[0]!=pursuit_vote[1])
        return pursuit_vote[i]?t("Ty: X · Partner: ENTER","You: X · Partner: ENTER"):t("Ty: ENTER · Partner: X","You: ENTER · Partner: X");
      const auto type=mode==Mode::Race?t("WYŚCIG ","RACE "):t("WSPÓŁPRACA ","CO-OP ");
      if(!ready[i])return type+t("Wybierz trasę","Choose a route");
      const auto route=pursuit_vote[i]?t("UCIECZKA ","BLACKOUT "):t("KLASYK ","CLASSIC ");
      return type+route+(ready[1-i]?std::to_string(int(std::ceil(countdown))):t("Czekaj","Waiting"));
    }
    if(ended&&pursuit&&mode==Mode::Coop)return t("UCIECZKA UDANA ","ESCAPED TOGETHER ")+format_time(clock)+"s";
    if(ended)return mode==Mode::Coop?t("WSPÓLNA DOSTAWA","DELIVERED TOGETHER"):finish[0]==finish[1]?t("REMIS","DRAW"):(finish[i]<finish[1-i]?t("WYGRANA","YOU WIN"):t("KONIEC WYŚCIGU","RACE FINISHED"));
    if(finish[i]>=0)return t("Twój czas: ","Your time: ")+format_time(finish[i])+"s";
    if(mode==Mode::Coop&&players[i]->state.won)return t("Czekaj na partnera przy wyjściu","Wait for partner at exit");
    if(pursuit)return (mode==Mode::Race?t("WYŚCIG ","RACE "):t("DUET ","CO-OP "))+t("UCIECZKA ","BLACKOUT ")+std::to_string(progress[i]+1)+"/6 "+format_time(clock)+"s";
    return (mode==Mode::Race?t("WYŚCIG","RACE"):t("WSPÓŁPRACA","CO-OP"))+"  "+std::to_string(std::min(Rooms,progress[i]+1))+"/8  "+format_time(clock)+"s";
  }
};
}

} // anonymous namespace
