#define TERMINAL_VELOCITY_NO_TUI_MAIN
#include "main.cpp"
#include "iceberg_search.hpp"
#include <stdexcept>

void check_harbor(bool good,const char *message) {
  if(!good)throw std::runtime_error(message);
  std::cout<<"PASS "<<message<<'\n';
}
void read_harbor(AdventureSession &s) {
  while(s.state.adventure.dialogue.active())s.dialogue_next();
}
void walk_harbor(AdventureSession &s,Rect target,bool grounded=false) {
  auto path=find_motion_path(s.grid,s.state,target,[&](const GameState &state){return !grounded||state.player.grounded;});
  if(!path.reached)throw std::runtime_error("No ordinary path in harbor "+std::to_string(s.grid.template_id)+" to "+std::to_string(target.x)+","+std::to_string(target.y));
  int deaths=s.state.deaths;
  for(auto c:path.actions)s.tick(c,.1);
  if(s.state.deaths!=deaths||(!s.state.won&&!s.state.player.rect().intersects(target)))throw std::runtime_error("Harbor input replay diverged");
}
void land_harbor(AdventureSession &s,size_t index) {
  auto [x,y]=s.grid.route_points.at(index);
  walk_harbor(s,{x-3,y-kPlayerHeight-.1,6,kPlayerHeight+.2},true);
}
void use_harbor(AdventureSession &s,InteractionKind kind,int id=-1) {
  for(auto node:s.grid.interactions)if(node.kind==kind&&(id<0||node.id==id)) {
    auto r=node.area;r.x-=1.5;r.y-=.9;r.w+=3;r.h+=1.8;
    walk_harbor(s,r);Controls c;c.interact=true;s.tick(c,1./120);read_harbor(s);return;
  }
  throw std::runtime_error("Harbor interaction missing");
}
void start_harbor_mission(AdventureSession &s,int mission) {
  s.begin_campaign(true);s.stage=2+mission*2;s.room=7;s.profile.interlude=true;s.load_room();s.state.menu=false;s.persist();
}
int main() {
  try {
    auto file=std::filesystem::temp_directory_path()/"terminal-velocity-harbor-test.dat";
    std::filesystem::remove(file);std::filesystem::remove(file.string()+".bak");
    iceberg::SessionOptions options;options.mute=true;options.seed=73;options.seed_override=true;
    AdventureSession s(options,file);
    for(int layout:{3,4})for(int mission=0;mission<3;++mission)for(int option:{0,1}) {
      s.begin_campaign(true);s.profile.layout_version=layout;
      s.stage=2+mission*2;s.room=iceberg::RoomsPerLeg-1;s.load_room();s.advance_room();
      const int template_id=s.grid.template_id;
      check_harbor(s.profile.interlude&&s.state.adventure.dialogue.active(),"entering the Harbor mission starts its instructions");
      AdventureSession resumed(options,file);resumed.begin_campaign(false);
      const auto expected=layout>=4?iceworld::harbor_mission_arrival(mission):iceberg::mission_arrival(mission);
      const auto &dialogue=resumed.state.adventure.dialogue;
      check_harbor(resumed.grid.template_id==template_id&&dialogue.active()&&
                   std::string_view(dialogue.lines.front().text.en)==expected.front().text.en,
                   "reloading the mission restores its layout-specific instructions");
      auto progressed_file=file;progressed_file+=".progressed";
      auto progressed_profile=resumed.profile;progressed_profile.switches=1;
      check_harbor(iceberg::SaveStore(progressed_file).save(progressed_profile),"fixture saves machinery used on an older build");
      AdventureSession progressed(options,progressed_file);progressed.begin_campaign(false);
      check_harbor(progressed.grid.switch_flags==1&&!progressed.state.adventure.dialogue.active(),
                   "a mission already underway resumes with its machinery state and no opening dialogue");
      std::filesystem::remove(progressed_file);std::filesystem::remove(progressed_file.string()+".bak");
      while(dialogue.active()&&!dialogue.choosing())resumed.dialogue_next();
      AdventureSession prompt(options,file);prompt.begin_campaign(false);
      check_harbor(prompt.state.adventure.dialogue.choosing()&&
                   prompt.state.adventure.dialogue.reply_scene==iceberg::HarborMissionReplyBase+mission,
                   "the unanswered Harbor exchange restores at the reply prompt");
      Controls choose;choose.navigate=option;choose.confirm=true;
      prompt.tick(choose,1./120);
      AdventureSession exchange(options,file);exchange.begin_campaign(false);
      const auto &lines=exchange.state.adventure.dialogue.lines;
      const auto &reply=iceberg::harbor_mission_reply(mission,option);
      check_harbor(lines.size()==2&&lines[0].speaker==iceberg::CourierSpeaker&&
                   std::string_view(lines[0].text.en)==reply.said.en&&
                   lines[1].speaker==reply.answer.speaker&&std::string_view(lines[1].text.pl)==reply.answer.text.pl,
                   "the chosen courier line and resident answer survive reload");
      read_harbor(exchange);
      AdventureSession finished(options,file);finished.begin_campaign(false);
      check_harbor(finished.grid.template_id==template_id&&!finished.state.adventure.dialogue.active(),
                   "the acknowledged instructions leave the restored mission playable");
    }
    auto sorting=iceworld::build_room(503,73,0);
    check_harbor(sorting.sorting_belts.size()==5,"the sorting office has five powered treads");
    for(size_t i=0;i<sorting.sorting_belts.size();++i) {
      const auto &belt=sorting.sorting_belts[i];
      check_harbor((belt.speed>0)==(i%2==0),"neighboring sorting treads run in opposite directions");
      auto rider=new_state(sorting);rider.player.x=belt.x+belt.width*.5;
      rider.player.y=belt.y-kPlayerHeight;rider.player.grounded=true;
      double x=rider.player.x;
      for(int tick=0;tick<48;++tick)world_step(rider,sorting,{},1./120);
      check_harbor(std::abs(rider.player.x-x-belt.speed*.4)<.02,"sorting tread carries a standing courier at the speed of its parcels");
      Controls leap;leap.jump_pressed=leap.jump_held=true;world_step(rider,sorting,leap,1./120);
      check_harbor(rider.player.vy<0&&rider.player.vx*belt.speed>0,"leaving the belt transfers its direction into the jump");
    }
    auto quay=iceworld::build_harbor_settlement_v4();
    auto riding=new_state(quay);auto sling=quay.platforms.front().at(0);
    riding.player.x=sling.x+3;riding.player.y=sling.y-kPlayerHeight;
    for(int tick=0;tick<360;++tick)world_step(riding,quay,{},1./120);
    check_harbor(riding.player.support==0&&sling.y-riding.player.rect().bottom()>12,"the quay sling lifts a rider to the high transfer");
    const auto lesson=iceworld::build_harbor_lesson_v4();
    {
      auto upper=new_state(lesson);
      auto &p=upper.player;
      p.x=74.;p.y=49.-kPlayerHeight;p.grounded=true;
      auto run=[&](int ticks,int move=0,bool jump=false){
        Controls c;c.move=move;c.jump_held=true;
        for(int i=0;i<ticks;++i){
          c.jump_pressed=jump&&i==0;
          world_step(upper,lesson,c,1./120);
        }
      };
      run(42,1,true);run(220);
      check_harbor(p.support==1&&p.rect().bottom()<37.,"the quay lift receives a running jump and reaches the crane balcony");
      run(50,1,true);run(44);
      check_harbor(p.grounded&&std::abs(p.rect().bottom()-33.)<.01,"the crane balcony is reachable from the lift");
      run(30,1);run(70,1,true);run(50);
      run(90,1,true);run(37,1);run(125);
      check_harbor(p.grounded&&p.x>100&&p.x<107,"the mast leads onto the upper crane walkway");
      run(82,1,true);run(322);
      check_harbor(p.support==2&&p.x>121,"the moving freight carries the courier across the channel");
      run(140,1,true);run(110,1);
      check_harbor(p.grounded&&p.x>132&&std::abs(p.rect().bottom()-43.)<.01&&upper.deaths==0,
        "the upper crossing reaches the far roof without a dash or death");
    }
    auto roof_view=new_state(lesson);
    roof_view.camera_x=164.3;
    roof_view.camera_y=33.2;
    CellFrame roof_frame;
    cell_frame_sink=[&](const CellFrame &frame){roof_frame=frame;};
    for(const auto language:{iceberg::Language::Polish,iceberg::Language::English})
      for(const int width:{34,110}) {
        roof_view.adventure.language=language;
        RenderGrid(lesson,roof_view,24,width,2).draw();
        const int left=5,top=5;
        std::string heading;
        for(int x=left;x<=left+20;++x)heading+=roof_frame[top+1][x].glyph;
        const auto arrow=roof_frame[top+1][left+17];
        check_harbor(heading==(language==iceberg::Language::Polish?
          "│ DO DOKÓW       →  │":"│ TO THE DOCKS   →  │")&&
          arrow.rgb==iceberg::Districts[0].light&&
          roof_frame[top+2][left].glyph=="╰"&&roof_frame[top+2][left+20].glyph=="╯"&&
          roof_frame[top+3][left+3].glyph=="║"&&roof_frame[top+3][left+17].glyph=="║"&&
          roof_frame[top+6][left+3].glyph=="║"&&roof_frame[top+6][left+17].glyph=="║"&&
          roof_frame[top+7][left+3].glyph=="╨"&&roof_frame[top+7][left+17].glyph=="╨",
          "the lesson exit sign has readable bilingual wayfinding and two continuous mounts");
      }
    cell_frame_sink={};
    const auto ferry=lesson.platforms.front().at(0);
    auto ferry_rider=new_state(lesson);
    ferry_rider.player.x=ferry.right()-kPlayerWidth-.2;
    ferry_rider.player.y=ferry.top()-kPlayerHeight;
    ferry_rider.player.grounded=true;
    ferry_rider.player.support=0;
    for(int tick=0;tick<360;++tick)world_step(ferry_rider,lesson,{},1./120);
    check_harbor(ferry_rider.deaths==0&&ferry_rider.player.support==0&&
      std::abs(ferry_rider.player.rect().right()-120.)<1e-6&&
      std::abs(ferry_rider.player.rect().bottom()-ferry.top())<1e-6,
      "the ferry stops carrying the rider into the berth wall and keeps them aboard");
    Controls disembark;disembark.move=1;disembark.jump_pressed=disembark.jump_held=true;
    for(int tick=0;tick<60;++tick) {
      world_step(ferry_rider,lesson,disembark,1./120);
      disembark.jump_pressed=false;
    }
    check_harbor(ferry_rider.player.x>120.&&ferry_rider.deaths==0,
      "the rider can still jump onto the quay from the ferry");
    auto boiler=s.campaign_authored(1,false);auto plume=boiler.air_fields.front();
    auto rising=new_state(boiler);rising.elapsed=.6;rising.player.x=plume.area.x+1;
    rising.player.y=plume.area.bottom()-3;double y=rising.player.y;
    for(int tick=0;tick<96;++tick)world_step(rising,boiler,{},1./120);
    check_harbor(y-rising.player.y>7,"the pressure plume lifts an airborne courier without a jump or dash");
    for(int id:{18,22}) {
      auto chimney=verified_room(id,73,1);
      add_expedition_steam(chimney);
      check_harbor(chimney.air_fields.size()==1&&verify_route(chimney).complete,
        "the Heatworks expedition has an optional steam chute and a verified through-route");
      const auto &jet=chimney.air_fields[0];
      auto pressure=new_state(chimney),idle=pressure;
      pressure.elapsed=jet.phase==0?1.2:3.6;
      idle.elapsed=pressure.elapsed+2.4;
      pressure.player.x=idle.player.x=jet.area.x+.7;
      pressure.player.y=idle.player.y=jet.area.bottom()-4.;
      for(int tick=0;tick<48;++tick){
        world_step(pressure,chimney,{},1./120);
        world_step(idle,chimney,{},1./120);
      }
      check_harbor(pressure.player.y+4<idle.player.y,"full pressure lifts the courier faster than the quiet cycle");
    }
    start_harbor_mission(s,0);
    auto rescue=s.grid.interactions.front();s.harbor_interact(rescue);
    check_harbor(!(s.grid.switch_flags&8),"Bogdan cannot depart before the physical power contacts");
    for(size_t i=1;i<=5;++i)land_harbor(s,i);
    check_harbor((s.grid.switch_flags&5)==5,"grounded traversal closes both contacts without repeated E interactions");
    use_harbor(s,InteractionKind::Rescue);
    check_harbor((s.grid.switch_flags&8)&&!(s.grid.switch_flags&2),"calling Bogdan starts the escort without completing the rescue");
    for(size_t i=6;i<=8;++i)land_harbor(s,i);
    s.persist();
    AdventureSession rescued(options,file);rescued.begin_campaign(false);
    check_harbor(rescued.grid.template_id==310&&(rescued.grid.switch_flags&56)==56,
      "escort reload restores the actual route contacts and reached lamps");
    for(size_t i=9;i<rescued.grid.route_points.size();++i)land_harbor(rescued,i);
    walk_harbor(rescued,rescued.grid.goal);
    check_harbor(rescued.state.won&&(rescued.grid.switch_flags&2),"rescue completes only after guiding Bogdan to the shelter");

    start_harbor_mission(s,1);use_harbor(s,InteractionKind::Carry);
    Controls dash;dash.move=1;dash.dash_pressed=true;s.tick(dash,1./120);
    check_harbor(s.grid.dash_locked()&&s.state.player.dash_time_left==0,"carried thermometer enforces the shared no-dash constraint");
    for(size_t i=1;i<=3;++i)land_harbor(s,i);
    use_harbor(s,InteractionKind::Valve,2);s.persist();
    AdventureSession measured(options,file);measured.begin_campaign(false);
    check_harbor(measured.grid.template_id==311&&(measured.grid.switch_flags&5)==5&&measured.grid.dash_locked(),
      "measured parcel and movement restriction survive save reload");
    for(size_t i=4;i<measured.grid.route_points.size();++i)land_harbor(measured,i);
    use_harbor(measured,InteractionKind::Deliver);walk_harbor(measured,measured.grid.goal);
    check_harbor(measured.state.won&&!measured.grid.dash_locked(),"ordinary-input measured delivery restores dash and opens the exit");

    start_harbor_mission(s,2);
    auto pump=*std::find_if(s.grid.interactions.begin(),s.grid.interactions.end(),[](auto &n){return n.kind==InteractionKind::Valve&&n.id==0;});
    s.harbor_interact(pump);
    check_harbor(!(s.grid.switch_flags&1),"starting a pump without gauge evidence is rejected with feedback");
    use_harbor(s,InteractionKind::Note,40);
    s.harbor_interact(pump);check_harbor(!(s.grid.switch_flags&1),"known pressure still requires the bypass before the pump");
    land_harbor(s,1);use_harbor(s,InteractionKind::Valve,1);
    check_harbor(!s.grid.solid_at(64,43),"opening the bypass physically releases the service shutter");
    land_harbor(s,2);use_harbor(s,InteractionKind::Valve,0);
    land_harbor(s,3);land_harbor(s,4);land_harbor(s,5);use_harbor(s,InteractionKind::Valve,3);
    check_harbor((s.grid.switch_flags&8)&&!(s.grid.switch_flags&4)&&!s.state.won,"sea outlet has a distinct recoverable consequence and cannot satisfy the homes");
    land_harbor(s,4);use_harbor(s,InteractionKind::Valve,2);
    check_harbor((s.grid.switch_flags&7)==7&&!(s.grid.switch_flags&8),"returning to the house valve recovers the heat-routing choice");
    land_harbor(s,5);land_harbor(s,6);walk_harbor(s,s.grid.goal);
    check_harbor(s.state.won,"resolved hydraulic puzzle has an ordinary-input route to its exit");

    s.begin_campaign(true);s.stage=2;s.room=0;s.profile.quests[0]=1;
    s.profile.itinerary=iceworld::make_itinerary(73,0);s.profile.itinerary[0]=500;s.load_room();s.state.menu=false;
    use_harbor(s,InteractionKind::Task,0);
    check_harbor(s.profile.quest_counts[0]==0&&(s.grid.switch_flags&(uint64_t(1)<<20)),"recovering a mailbag does not count as delivering it");
    s.persist();AdventureSession mail(options,file);mail.begin_campaign(false);
    check_harbor(mail.grid.template_id==500&&(mail.grid.switch_flags&(uint64_t(1)<<20))&&mail.profile.quest_counts[0]==0,
      "undelivered letters remain in the bag after a real save reload");
    walk_harbor(mail,mail.grid.goal);
    check_harbor(mail.profile.quest_counts[0]==1&&(mail.profile.task_items[0]&1),"crossing the actual destination dispatch delivers one mailbag");
    mail.harbor_step(mail.state.player,mail.state.deaths);
    check_harbor(mail.profile.quest_counts[0]==1,"delivery cannot be counted twice");

    s.begin_campaign(true);s.state.menu=false;
    check_harbor(s.grid.template_id==600,"new campaigns begin on the inhabited architectural quay");
    {
      auto shot=s.state;
      shot.adventure.door_left=0;
      CellFrame frame;
      cell_frame_sink=[&](const CellFrame &cells){frame=cells;};
      for(auto [width,height]:{std::pair{34,24},{56,20},{110,34}}) {
        update_camera(shot,s.grid,width,height-7,2.,10.);
        shot.adventure.presentation_time=1.;
        RenderGrid(s.grid,shot,height,width,2.).draw();
        const auto initial=frame;
        int lettering=0,edge=0;
        for(const auto &row:frame)for(const auto &cell:row) {
          lettering+=cell.rgb==0xf5cc81&&cell.glyph!=" ";
          edge+=cell.color==Color::Player&&cell.braille_mask!=0;
        }
        check_harbor(lettering>=4&&edge>0,"the post office sign and walkable quay edge remain distinct");
        shot.adventure.presentation_time=13.;
        RenderGrid(s.grid,shot,height,width,2.).draw();
        int windows=0;
        for(int y=4;y<height-3;++y)for(int x=0;x<width;++x) {
          const auto &a=initial[y][x],&b=frame[y][x];
          if(a.color==Color::Player&&a.braille_mask&&b.braille_mask!=a.braille_mask)
            throw std::runtime_error("ambient light changed a walkable edge");
          if(a.glyph=="▐"&&b.glyph==a.glyph&&a.rgb!=b.rgb)++windows;
        }
        if(width==110)check_harbor(windows>0,"distant windows change on the presentation clock");
      }
      cell_frame_sink={};
    }
    auto worker=std::find_if(s.grid.interactions.begin(),s.grid.interactions.end(),
      [](const Interaction &node){return node.kind==InteractionKind::DockWorker;});
    check_harbor(worker!=s.grid.interactions.end(),"the quay dockworker has a real conversation target");
    auto worker_view=s.state;
    worker_view.camera_y=worker->area.bottom()-11.17;
    worker_view.adventure.door_left=0;
    CellFrame worker_frame;
    cell_frame_sink=[&](const CellFrame &frame){worker_frame=frame;};
    for(const int width:{34,110})for(const double phase:{.1,1.}) {
      worker_view.camera_x=worker->area.x-(width==34?4.87:13.13);
      worker_view.adventure.presentation_time=phase;
      RenderGrid(s.grid,worker_view,24,width,2).draw();
      const auto cell_at=[&](uint32_t color,const std::string &glyph) {
        for(int y=4;y<21;++y)for(int x=0;x<width;++x) {
          const auto &cell=worker_frame[y][x];
          if(cell.rgb==color&&cell.glyph==glyph)return std::pair{x,y};
        }
        return std::pair{-1,-1};
      };
      const auto [helmet_x,helmet_y]=cell_at(0xc8a562,"█");
      const auto stripe=cell_at(0xd5c48b,"▄");
      const auto tag=cell_at(0xbbae86,"▤");
      const auto hand=cell_at(0xbf967b,phase<.45?"╱":"╸");
      check_harbor(helmet_x>=0&&stripe==std::pair{helmet_x,helmet_y+2}&&
        tag==std::pair{helmet_x+5,helmet_y+2}&&
        hand==std::pair{helmet_x+2,helmet_y+(phase<.45?1:2)},
        "dockworker clothing and both cargo-tag poses align at compact and wide widths");
    }
    cell_frame_sink={};
    auto talk_area=worker->area;
    talk_area.x-=1.4;talk_area.w+=2.8;
    walk_harbor(s,talk_area,true);
    s.profile.language=iceberg::Language::English;
    Controls chat;chat.interact=true;
    auto elapsed=s.state.elapsed;
    auto story=s.profile.story;
    s.tick(chat,.1);
    auto first=s.state.adventure.notice;
    check_harbor(first.starts_with("Dockworker: ")&&!s.state.adventure.dialogue.active()&&s.state.elapsed>elapsed&&s.profile.story==story,
      "dockworker conversation shows one line while play continues");
    s.tick(chat,.1);
    check_harbor(s.state.adventure.notice.starts_with("Dockworker: ")&&s.state.adventure.notice!=first,
      "a repeat conversation draws a different line");
    s.profile.language=iceberg::Language::Polish;
    s.tick(chat,.1);
    check_harbor(s.state.adventure.notice.starts_with("Doker: "),"dockworker banter follows the game language");
    s.begin_campaign(true);
    s.state.menu=false;
    use_harbor(s,InteractionKind::Npc,0);
    use_harbor(s,InteractionKind::Secret,0);
    check_harbor(s.profile.hidden_room==0,"the original first secret remains reachable through real hub movement");
    use_harbor(s,InteractionKind::Note,10);
    AdventureSession corridor(options,file);corridor.begin_campaign(false);
    check_harbor(corridor.profile.hidden_room==0,"reload resumes inside the secret corridor");
    use_harbor(corridor,InteractionKind::Return);
    check_harbor(corridor.profile.hidden_room<0&&std::abs(corridor.state.player.x-28)<1&&
      std::abs(corridor.state.player.rect().bottom()-43)<.01,
      "the secret corridor returns to the quay roof entrance after reload");
    check_harbor(corridor.state.spawn_x==6,"the return position preserves the original retry lamp");
    use_harbor(corridor,InteractionKind::Board,0);
    check_harbor(corridor.grid.template_id==601,"the quay board opens the authored rooftop lesson");
    use_harbor(corridor,InteractionKind::Secret,1);
    check_harbor(corridor.profile.hidden_room==1,"the earned second secret remains reachable on the new lesson route");
    use_harbor(corridor,InteractionKind::Note,11);
    use_harbor(corridor,InteractionKind::Return);
    check_harbor(corridor.grid.template_id==601&&std::abs(corridor.state.player.x-99)<1&&
      std::abs(corridor.state.player.rect().bottom()-30)<.01,
      "the internal line returns to the upper lesson entrance");

    corridor.stage=7;corridor.load_room();
    Controls enter;enter.interact=true;
    Controls leave;leave.interact=true;leave.move=1;leave.dash_pressed=true;
    const auto period=corridor.grid.platforms.front().period;
    for(double phase:{period*.25,period*.75}) {
      AdventureSession entrance(options,file);entrance.begin_campaign(false);
      entrance.stage=7;entrance.load_room();entrance.state.elapsed=phase;
      const auto lift=entrance.grid.platforms.front().at(phase);
      entrance.state.player.x=83;entrance.state.player.y=lift.y-kPlayerHeight;
      entrance.tick(enter,1./120);
      check_harbor(entrance.profile.hidden_room==2,"the reservoir entrance opens at either end of the lift's travel");
      AdventureSession reservoir(options,file);reservoir.begin_campaign(false);
      check_harbor(reservoir.profile.hidden_room==2,"the reservoir detour can be resumed from disk");
      reservoir.tick(leave,.1);
      check_harbor(reservoir.profile.hidden_room<0&&reservoir.state.player.support==0&&reservoir.state.player.dash_available&&
        reservoir.state.elapsed==phase&&std::abs(reservoir.state.player.rect().bottom()-lift.y)<.01,
        "the reservoir returns onto the lift at the saved phase without carrying a queued dash outside");
      reservoir.tick({},.1);
      check_harbor(reservoir.state.player.support==0&&std::abs(reservoir.state.player.rect().bottom()-
        reservoir.grid.platforms.front().at(reservoir.state.elapsed).y)<.01,"the courier rides the lift after returning");
    }

    AdventureSession chamber(options,file);chamber.begin_campaign(false);
    chamber.profile.hidden_room=2;chamber.profile.discoveries&=~4u;chamber.load_room();
    auto no_dash=chamber.grid;
    no_dash.dash_lock=no_dash.switch_flags=1;
    auto cross=[&](Rect target,bool lift) {
      auto path=find_motion_path(no_dash,chamber.state,target,[&](const GameState &state) {
        return state.player.grounded&&(!lift||state.player.support==0);
      });
      if(!path.reached)throw std::runtime_error("No no-dash route in the reservoir");
      for(auto step:path.actions)chamber.tick(step,.1);
      return chamber.state.player.grounded&&(!lift||chamber.state.player.support==0)&&
        chamber.state.player.rect().intersects(target)&&chamber.state.deaths==0;
    };
    const Rect lift_route{32,39,6,11};
    check_harbor(cross(lift_route,true),"the flooded reservoir has a no-dash route onto its service lift");
    for(int i=0;i<45;++i)chamber.tick({},1./120);
    check_harbor(chamber.state.player.support==0&&cross({56,37,4,5},false),
      "the reservoir lift carries a rider to the log's raised landing");
    chamber.tick(enter,1./120);
    check_harbor((chamber.profile.discoveries&4)&&chamber.state.adventure.dialogue.active(),
      "the raised reservoir log records the original discovery");
    read_harbor(chamber);
    check_harbor(cross(lift_route,true)&&cross({4,44,4,4},false),
      "normal jumps and the lift lead back from the reservoir log to its return door");
    chamber.tick(leave,.1);
    check_harbor(chamber.profile.hidden_room<0&&chamber.state.player.support==0,
      "the chamber returns to the original pumping station lift");

    std::filesystem::remove(file);std::filesystem::remove(file.string()+".bak");
    return 0;
  }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
