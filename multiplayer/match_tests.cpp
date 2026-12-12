#define TERMINAL_VELOCITY_NO_TUI_MAIN
#include "../main.cpp"
#include "match.hpp"
#include "../iceberg_circuit_pilot.hpp"
#include <source_location>
int main(){
 party::Match race(party::Mode::Race,123),coop(party::Mode::Coop,123);
 auto check=[](bool ok,std::source_location at=std::source_location::current()){if(!ok)throw std::runtime_error("Match invariant failed at line "+std::to_string(at.line()));};
 for(auto *m:{&race,&coop}){
  check(m->players[0]->grid.seed==m->players[1]->grid.seed && m->players[0]->grid.template_id==m->players[1]->grid.template_id);
  m->connected={true,true};std::array<Controls,2> c;c[0].confirm=true;c[1].confirm=true;
  for(int n=0;n<362;++n)m->step(c);
  check(m->started);check(m->clock<.1);
  c[0]={.journal=true};c[1]={.journal=true};m->step(c);
  check(!m->players[0]->state.journal&&!m->players[1]->state.journal);
  m->connected[1]=false;const auto before=m->clock;m->step({});check(m->clock==before);
  check(!m->partner(0)&&m->players[0]->state.ghosts.empty());
  m->connected[1]=true;check(m->partner(0)==&m->players[1]->state);
 }
 {
  auto &self=*coop.players[0];
  auto partner=self.state;
  partner.player.x+=6.;
  auto render=[&](const GameState *other) {
    CellFrame frame;
    cell_frame_sink=[&](const CellFrame &drawn){frame=drawn;};
    RenderGrid(self.grid,self.state,34,110,2.,other).draw();
    cell_frame_sink={};
    return frame;
  };
  auto positions=[](const CellFrame &frame,uint32_t ink) {
    std::vector<int> result;
    for(size_t y=4;y+3<frame.size();++y)for(size_t x=0;x<frame[y].size();++x)
      if(frame[y][x].rgb==ink||frame[y][x].background==ink)result.push_back(int(y*110+x));
    return result;
  };
  const auto solo=render(nullptr),together=render(&partner);
  check(positions(solo,0x55b8cc).empty()&&!positions(together,0x55b8cc).empty());
  check(!positions(together,0x526fa1).empty());
  partner.player.facing*=-1;
  check(positions(together,0x526fa1)!=positions(render(&partner),0x526fa1));
  check(positions(render(&self.state),0x55b8cc).empty());
  self.state.adventure.map=self.state.adventure.map_room=true;
  check(positions(render(&partner),0x55b8cc).empty());
  self.state.adventure.map=self.state.adventure.map_room=false;
 }
 coop.players[0]->grid.switch_flags=1;coop.step({});check(coop.players[1]->grid.switch_flags&1);
 coop.players[0]->state.won=true;coop.step({});check(coop.progress[0]==0&&coop.progress[1]==0);
 race.players[0]->state.won=true;race.step({});check(race.progress[0]==1&&race.progress[1]==0);
 check(!race.partner(0)&&!race.partner(1));
 for(int width:{34,40,76,160})for(int slot:{0,1}){
  CellFrame frame(3,std::vector<Cell>(width));
  race.players[slot]->profile.language=slot?iceberg::Language::Polish:iceberg::Language::English;
  race.header(frame,slot,"123456");
  std::string line;for(auto &cell:frame[0])line+=cell.glyph;
  check(line.find("123456")!=std::string::npos);
  check(line.find("P1 ▪◆")!=std::string::npos&&line.find("P2 ◆")!=std::string::npos);
  check(frame[0][width-24].rgb==0xffce81&&frame[0][width-12].rgb==0x70dae3);
 }
 std::cout<<"PASS separate courier progress and partner visibility across rooms and reconnects\n";
 for(int room=0;room<8;++room){for(auto &p:coop.players)p->state.won=true;for(int t=0;t<73;++t)coop.step({});}
 check(coop.ended&&coop.finish[0]==coop.finish[1]);
 // Actual controls must move both couriers through the eight-room expedition.
 for(auto mode:{party::Mode::Race,party::Mode::Coop}) {
  party::Match played(mode,73);played.connected={true,true};played.ready={true,true};played.started=true;
  std::array<RoutePilot,2> pilots;std::array<int,2> last_room{};
  for(int tick=0;tick<120000&&!played.ended;++tick) {
   std::array<Controls,2> input;
   for(int i=0;i<2;++i){if(last_room[i]!=played.progress[i]){pilots[i]={};last_room[i]=played.progress[i];}
    input[i]=pilots[i].controls(played.players[i]->grid,played.players[i]->state);}
   played.step(input);
  }
  if(!played.ended)throw std::runtime_error("Ordinary-input multiplayer route stalled at "+std::to_string(played.progress[0])+","+std::to_string(played.progress[1]));
 }
 party::Match abandoned(party::Mode::Race,1);abandoned.started=true;abandoned.connected={true,false};
 for(int tick=0;tick<3602;++tick)abandoned.step({});
 check(abandoned.ended&&abandoned.forfeit&&abandoned.forfeit_winner==0);
 party::Match finished_before_drop(party::Mode::Race,1);finished_before_drop.started=true;finished_before_drop.connected={false,true};finished_before_drop.finish[0]=10;
 for(int tick=0;tick<3602;++tick)finished_before_drop.step({});
 check(finished_before_drop.forfeit_winner==0);
 for(auto mode:{party::Mode::Race,party::Mode::Coop}) {
  party::Match match(mode,73);match.connected={true,true};
  std::array<Controls,2> votes{};
  votes[0].dash_pressed=true;votes[1].confirm=true;
  match.step(votes);
  for(int tick=0;tick<370;++tick)match.step({});
  check(!match.started&&match.countdown==3.&&match.status(0).find("Partner")!=std::string::npos);
  votes[1]=votes[0];match.step(votes);
  for(int tick=0;tick<365&&!match.started;++tick)match.step({});
  check(match.pursuit&&match.room_count()==6);
  match.connected[1]=false;
  const auto front=match.players[0]->state.blackout.front;
  match.step({});check(match.players[0]->state.blackout.front==front);
  match.connected[1]=true;
  if(mode==party::Mode::Coop) {
    std::array<Controls,2> help{};help[0].interact=true;
    match.step(help);
    check(!match.rescue[0]&&match.rescue[1]&&match.players[1]->state.blackout.relief>7.);
    match.step(help);check(match.players[1]->state.blackout.relief<8.);
  }
  std::array<Controls,2> retry{};retry[1].restart=true;
  match.step(retry);
  check(match.players[1]->state.deaths==1);
  check(match.players[0]->state.deaths==int(mode==party::Mode::Coop));
  std::array<int,2> last{},ticks{};
  for(int tick=0;tick<4800&&!match.ended;++tick) {
    std::array<Controls,2> move{};
    for(int i=0;i<2;++i) {
      if(match.finish[i]>=0)continue;
      if(last[i]!=match.progress[i]){last[i]=match.progress[i];ticks[i]=0;}
      // Distinct start times exercise same-room sharing and independent race clocks.
      if(ticks[i]>=i*4)move[i]=circuit_input(match.players[i]->district,ticks[i]-i*4);
      ++ticks[i];
    }
    match.step(move);
    if(mode==party::Mode::Coop)check(match.progress[0]==match.progress[1]);
  }
  if(!match.ended)throw std::runtime_error("Blackout route stalled at "+std::to_string(match.progress[0])+","+std::to_string(match.progress[1]));
  check(match.progress[0]==6&&match.progress[1]==6);
  check(mode==party::Mode::Coop?match.finish[0]==match.finish[1]:match.finish[0]<match.finish[1]);
  if(mode==party::Mode::Race) {
    CellFrame results(24,std::vector<Cell>(34));
    match.header(results,0,"123456");
    for(int i=0;i<2;++i) {
      std::string line;for(const auto &cell:results[21+i])line+=cell.glyph;
      check(line.find(party::Match::format_time(match.finish[i]))!=std::string::npos);
    }
  }
  std::cout<<"PASS blackout "<<(mode==party::Mode::Race?"race":"co-op")<<" with lobby vote, reconnect, retry and two control streams through all six districts\n";
 }
 party::Lobby lobby;lobby.tick(8);lobby.tick(0);lobby.tick(256);
 check(lobby.submitted&&lobby.args.mode=="coop"&&lobby.args.room=="new");
 for(auto [cols,rows]:{std::pair{34,24},std::pair{60,20},std::pair{110,34}}){auto frame=lobby.draw(cols,rows);check(int(frame.size())==rows&&int(frame[0].size())==cols);}
 std::cout<<"PASS native co-op menu and compact room editor layouts\n";
 std::cout<<"PASS disconnect grace expires without claiming a cooperative completion\n";
 std::cout<<"PASS ordinary-input race and co-op finish all eight rooms\n";
 std::cout<<"PASS common route, ready countdown, disconnect freeze, race independence, shared machinery, cooperative exits and finish\n";
}
