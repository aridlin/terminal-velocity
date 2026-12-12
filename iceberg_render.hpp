// RenderGrid member functions: one Unicode cell framebuffer for terminal and SDL.
  uint32_t iceberg_base_background() const {
    if(!grid_.adventure_level)return 0x191418;
    if(grid_.room_role==iceberg::RoomRole::Secret)return 0x090e13;
    static const uint32_t colors[]={0x101923,0x20181b,0x1c1825,0x101622,0x11201d,0x161c28};
    return colors[std::clamp(grid_.district,0,5)];
  }
  static uint32_t blend_light(uint32_t from,uint32_t to,double amount) {
    uint32_t result=0;
    for(int shift:{0,8,16})result|=uint32_t(((from>>shift)&255)*(1-amount)+((to>>shift)&255)*amount)<<shift;
    return result;
  }
  uint32_t iceberg_light(double wx,double wy) const {
    uint32_t base=iceberg_base_background();
    if(grid_.room_role==iceberg::RoomRole::Secret)return base;
    double warm=0,cold=0;
    for(auto [x,y]:grid_.checkpoint_points) {
      double dx=wx-x,dy=wy-(y-.8);
      warm=std::max(warm,std::max(0.,1-(dx*dx+dy*dy*.7)/23));
    }
    for(size_t i=0;i<grid_.refills.size();++i)if(state_.refill_cooldown[i]<=0) {
      auto [x,y]=grid_.refills[i];double dx=wx-x,dy=wy-y;
      cold=std::max(cold,std::max(0.,1-(dx*dx+dy*dy)/8));
    }
    warm=std::floor(warm*6)/6;cold=std::floor(cold*4)/4;
    return blend_light(blend_light(base,0x68502b,warm*.23),0x214d58,cold*.25);
  }
  std::string tr(const char *pl,const char *en) const {
    return iceberg::tr(state_.adventure.language,pl,en);
  }
  std::string save_failure_hint() const {
    return tr("Błąd zapisu — postęp pozostaje w tej sesji.","Save error — progress remains in this session.");
  }
  std::string branch_door_hint() const {
    return tr("E: przejście B · ENTER: główne","E: passage B · ENTER: main");
  }
  std::string ledge_hint() const {
    return state_.ssh_basic?tr("Skok: wejdź · S: puść","Jump: climb · S: drop"):
      tr("Skok: wejdź · Puść: spadnij","Jump: climb · Release: drop");
  }
  std::string fragile_footing_hint() const {
    const int support=state_.player.support;
    if(support<0||size_t(support)>=grid_.platforms.size())return {};
    const auto &platform=grid_.platforms[size_t(support)];
    if(platform.pressure_piston)return tr("Dół + skok · Wyrzut","Down + Jump · Launch");
    if(!platform.fragile||platform.crack_age(state_,size_t(support),state_.elapsed)>=MovingPlatform::CrackTime)
      return {};
    if(platform.icy||platform.rime_shelf)return tr("Lód pęka · Skacz!","Ice cracking · Jump!");
    if(grid_.template_id==iceberg::ArchiveGlassRoom)return tr("Szyba pęka · Skacz!","Glass cracking · Jump!");
    if(grid_.district==5)return tr("Belka się ugina · Skacz!","Beam buckling · Jump!");
    return tr("Donica pęka · Skacz!","Planter cracking · Jump!");
  }
  std::string gameplay_hint() const {
    const auto &view=state_.adventure;
    const auto &player=state_.player;
    if(view.notice_left>0&&!view.entry_notice)return view.notice;
    const auto &job=state_.parcel;
    if(job.at_lamp(player)) {
      const auto hint=job.job==Dispatch::Job::Battery?tr("E · Bateria (4 s)","E · Battery (4 s)"):
        job.job==Dispatch::Job::Glass?tr("E · Szkło bez zrywu","E · Glass (no dash)"):
        tr("E · Paczka do ostemplowania","E · Parcel for stamping");
      return state_.blackout.enabled&&!state_.blackout.moving?
        tr("Ruszaj, by zacząć · ","Move to start · ")+hint:hint;
    }
    if(job.carrying&&state_.blackout.enabled&&!state_.blackout.moving)return tr("Ruszaj! Żetony cofają ciemność.","Move to start. Tokens push back the blackout.");
    if(job.carrying) {
      if(job.job==Dispatch::Job::Glass)return tr("Szkło · Bez zrywu do bramy","Glass · No dash until delivery");
      if(job.job==Dispatch::Job::Battery)
        return tr("Bateria ","Battery ")+fixed(job.charge)+" s · "+tr("Żeton +0,4 s","Token +0.4 s");
      if(job.job==Dispatch::Job::Stamp&&!job.stamped)
        return grid_.district==4?tr("Złap pnącze po stempel","Catch the vine to stamp"):tr("Złap wyciąg po stempel","Catch the tow to stamp");
      if(job.stamped)return tr("Stempel ✓ · Do bramy","Stamped · Reach the gate");
    }
    if(grid_.on_tow(player.vine))return tr("Skok, by puścić uchwyt","Jump to leave the tow");
    if(player.vine>=0)return tr("Skok: puść pnącze","Jump: release vine");
    if(!view.prompt.empty())return view.prompt;
    for(const auto &tow:grid_.tows) {
      const auto [x,y]=tow.handle(state_.elapsed);
      if(std::abs(player.x-x)<6.&&std::abs(player.y-y)<5.5)
        return tr("Przytrzymaj skok, by złapać","Hold jump to grab the tow");
    }
    for(const auto &vine:grid_.vines) {
      const auto [x,y]=vine.tip(state_.vine_time());
      if(std::abs(player.x-x)<7.&&std::abs(player.y-y)<5.5)
        return tr("Przytrzymaj skok, by złapać","Hold jump to grab vine");
    }
    if(*view.traversal_hint.pl)return "[B] "+view.traversal_hint.get(view.language);
    if(view.notice_left>0)return view.notice;
    return quest_focus_hint();
  }
  void paint_text(int row,int col,const std::string &s,uint32_t rgb,bool bold=false) {
    for(auto ch:glyphs(s))put(row,col++,{ch,Color::Text,false,bold,0,rgb});
  }
  void world_text(double x,double y,const std::string &s,uint32_t rgb) {
    auto [sx,sy]=screen(x,y);
    if(sy>=4&&sy<rows_-3)paint_text(sy,sx,s,rgb);
  }
  std::vector<std::string> wrap(const std::string &s,int width) const {
    std::vector<std::string> result;
    std::istringstream words(s);std::string word,line;
    while(words>>word) {
      if(!line.empty()&&int(glyphs(line).size()+1+glyphs(word).size())>width){result.push_back(line);line.clear();}
      if(!line.empty())line+=' ';
      line+=word;
    }
    if(!line.empty())result.push_back(line);
    return result;
  }
  void frame(int top,int left,int width,int height,uint32_t rgb) {
    fill(top,left,width,height,Color::Default);
    paint_text(top,left,"╭",rgb);paint_text(top,left+width-1,"╮",rgb);
    paint_text(top+height-1,left,"╰",rgb);paint_text(top+height-1,left+width-1,"╯",rgb);
    for(int x=1;x<width-1;++x){paint_text(top,left+x,"─",rgb);paint_text(top+height-1,left+x,"─",rgb);}
    for(int y=1;y<height-1;++y){paint_text(top+y,left,"│",rgb);paint_text(top+y,left+width-1,"│",rgb);}
  }
  Cell iceberg_background(double wx,double wy,int x,int y) const {
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    int a=int(std::floor(wx*.65)),b=int(std::floor(wy));
    uint32_t shade=d.shadow;
    auto c=[&](const char *glyph,uint32_t color){return Cell{glyph,Color::Decor,false,false,0,color};};
    // Distant architecture moves more slowly than foreground geometry.
    if(grid_.room_role==iceberg::RoomRole::Settlement) {
      if(b>=31&&b<49) {
        if(a%14==0)return c("│",shade);
        if(b==33||b==40)return c("─",shade);
        if(b%7==2&&a%7==3)return c("▪",d.stone);
      }
    }
    switch(grid_.district) {
    case 0:
      if(b>42&&(a*7+b+int(state_.elapsed*2))%79==0)return c("∘",d.stone);
      if(b>48&&a%9==0)return c("║",shade);
      if(b>55&&((a+b+int(state_.elapsed*.7))%11==0))return c("∿",d.stone);
      if(b==39&&a%17<8)return c("─",shade);
      break;
    case 1:
      if(a%18<3&&(b+int(state_.elapsed*3))%9==0)return c("░",shade);
      if(a%18==0||a%18==1)return c("│",shade);
      if(b%11==0)return c("═",shade);
      if(a%18==8&&b%11==5)return c("◉",d.stone);
      break;
    case 2:
      if(b%14==0&&a%23<17)return c("▁",shade);
      if(a%23==0)return c("┊",shade);
      if(b%14==7&&a%5==1)return c("▪",d.stone);
      break;
    case 3:
      if(a%23==0)return c("│",shade);
      if(b%13==0&&a%23<16)return c("─",shade);
      if((b%13==4||b%13==8)&&a%23>=3&&a%23<13&&a%2)return c("▥",shade);
      break;
    case 4:
      if(a%21==0)return c("│",shade);
      if(a%21==10&&b%16==3)return c("┼",shade);
      if((a-b)%19==0)return c("╱",shade);
      break;
    default:
      if((a+b)%27==0)return c("╱",shade);
      if((a-b+300)%29==0)return c("╲",shade);
      break;
    }
    if((x*37+y*19+int(state_.elapsed*.5))%251==0)return c("·",d.stone);
    if(wy<6+std::sin(wx*.06)*2)return c("░",shade);
    return {};
  }
  void world_art(double x,double y,const std::vector<std::string> &lines,uint32_t rgb,bool opaque=false) {
    // Keep drawn terrain clear. The courier sprite covers the scenery
    // later, leaving its transparent cells intact.
    auto [origin_x,origin_y]=screen(x,y);
    if(origin_x>=cols_||origin_y>=rows_-3||origin_y+int(lines.size())<=4)return;
    for(size_t r=0;r<lines.size();++r) {
      int sy=origin_y+int(r);
      if(sy<4||sy>=rows_-3)continue;
      // UTF-8 byte length is a conservative upper bound on occupied cells.
      if(origin_x+int(lines[r].size())<=0)continue;
      auto glyph=glyphs(lines[r]);
      for(size_t c=0;c<glyph.size();++c) {
        int sx=origin_x+int(c);
        if(sx<0||sx>=cols_||(!opaque&&glyph[c]==" "))continue;
        double wx=x+c*scale_,wy=y+r*aspect_*scale_;
        if(grid_.solid_at(int(std::floor(wx)),int(std::floor(wy)))||
           grid_.hazard_at(int(std::floor(wx)),int(std::floor(wy))))continue;
        put(sy,sx,{glyph[c],Color::Text,false,false,0,rgb});
      }
    }
  }
#include "iceberg_revision_scenery.hpp"
#include "iceberg_structure.hpp"
#include "iceberg_quay_scenery.hpp"
#include "iceberg_district_depth.hpp"
#include "iceberg_scenery.hpp"
#include "iceberg_expedition_scenery.hpp"
#include "iceberg_sprites.hpp"
#include "iceberg_portraits.hpp"
#include "iceberg_props.hpp"
#include "iceberg_jubilee_scenery.hpp"
#include "iceberg_estate_scenery.hpp"
#include "iceberg_archive_scenery.hpp"
#include "iceberg_gardens_scenery.hpp"
#include "iceberg_crown_scenery.hpp"
  void draw_iceberg_landmarks() {
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    if(iceberg::circuit_room(grid_.template_id)) {
      const double row=aspect_*scale_;
      switch(grid_.district) {
        case 0:
          draw_quay_wire(7,48,16,48);
          draw_quay_wire(34,48,42,48);
          for(double x:{17.,32.}) {
            world_art(x-.4,48-2*row,{"╔═╗","╨╫╨"},0xb89461);
            for(double y=48.;y<55.;y+=row)world_art(x,y,{"╫"},0x61808b);
          }
          for(double x=18;x<32;x+=scale_)
            world_text(x,52.+.2*std::sin(2*x+state_.elapsed*3),"≈",0x4288a1);
          break;
        case 1:
          draw_scenery_pipe({{4,48},{4,35},{16,35},{16,38}},0x926657);
          draw_scenery_pipe({{25,41},{25,51},{16,51},{16,49}},0x946753);
          world_art(15,35,{"╔═══╗","║ ◴ ║","╚═╤═╝"},0xc38d64);
          break;
        case 2:
          for(double x:{15.,22.5}) {
            for(double y=45.;y<49.5;y+=row)world_text(x,y,"│",0x967681);
            world_art(x,45.,{"╥"},0xf0ac86);
          }
          for(double x=13.;x<25.;x+=scale_)world_text(x,45.,"─",0x927c82);
          break;
        case 3:
          draw_sorting_belts();
          for(double x:{12.,20.5}) {
            for(double y=33.;y<41.;y+=row)world_text(x,y,"┆",0x75889e);
            world_text(x,41.-row,"╨",0xafc3cc);
          }
          break;
      }
      return;
    }
    if(grid_.template_id==330){draw_epilogue_landmarks();return;}
    if(iceworld::harbor_v4_room(grid_.template_id)||iceworld::harbor_v4_mission(grid_.template_id)||grid_.template_id==600||grid_.template_id==601){draw_harbor_landmarks();return;}
    if(grid_.district==5&&grid_.room_role!=iceberg::RoomRole::Secret){draw_crown_landmarks();return;}
    if(grid_.template_id==303){draw_jubilee_monument();return;}
    if(grid_.district==2&&grid_.room_role!=iceberg::RoomRole::Secret){draw_estate_landmarks();return;}
    if(grid_.district==3&&grid_.room_role!=iceberg::RoomRole::Secret){draw_archive_landmarks();return;}
    if(grid_.district==4&&grid_.room_role!=iceberg::RoomRole::Secret){draw_garden_landmarks();return;}
    bool secret=grid_.room_role==iceberg::RoomRole::Secret;
    if(secret) {
      if(grid_.template_id==200) {
        for(int i=0;i<4;++i)world_art(21+i*12,48-6.875*aspect_*scale_,{
          "┌───────────┐", "│ ╭───╮     │", "│ │ ░ │  ▯  │", "│ ╰───╯     │", "│      ○    │", "│           │", "└───────────┘"},0x52626a);
        world_art(22,36,{"11   12   13   15","╶────────────────╴"},0x87989c);
        world_art(64,44,{"╭──╮","│≋ │","╰──╯"},0xaca79b);
      } else if(grid_.template_id==201) {
        world_art(46,37,{"┌──────────────┐","│ ▤▤▤▤▤▤▤▤▤▤▤▤ │","│ ▤▤▤▤▤▤▤▤▤▤▤▤ │","│              │",(state_.adventure.discoveries&4)?"│  41  /  41   │":"│  41  /  40   │","│              │","│    ○    ▣    │","└──────┬───────┘","       │"},0x7e939b);
        world_art(8,32,{"┌─────────────────────────────────────────────────────────────────┐","│                                                                 │"},0x28363c);
      } else if(grid_.template_id==200+iceberg::UnnumberedFloor) {
        draw_unnumbered_floor();
      } else if(grid_.template_id==iceberg::NightPlatformTemplate) {
        draw_night_platform();
      } else {
        const auto &lift=grid_.platforms.front();
        const auto deck=lift.at(state_.elapsed);
        const double center=deck.x+deck.w*.5,weight_x=deck.right()+2.5;
        const double weight_y=2*lift.base.y-deck.y;
        draw_scenery_pipe({{31,50},{31,34},{43,34},{43,50}},0x537485);
        draw_scenery_pipe({{center,deck.y},{center,34},{weight_x,34},{weight_x,weight_y}},0x849fad);
        prop_art(center,35,{"╭───╮","│ ◉ │","╰─┬─╯"},0xabc6ce);
        prop_art(weight_x,weight_y+1.1,{"┌─┐","│▓│","└─┘"},0x8ca6b5);
        draw_scenery_pipe({{1,35},{14,35},{14,40},{26.5,40},{26.5,44}},0x688895);
        prop_art(14,41.2,{"┌───┐","│ ◴ │","└─┬─┘"},0xa5c2c7);
        const double drip=std::fmod(state_.elapsed,1.6);
        if(drip<1)world_text(26.5,44.+6.*drip*drip,drip<.84?"╵":"∿",0x91cddb);
        draw_scenery_pipe({{76,31},{63,31},{63,38},{60,38}},0x688895);
        prop_art(58.5,42,{"╔═══════╗","║ 00:07 ║","╠═══════╣","║ ▤ ▪ ▪ ║","╚══╤═╤══╝"},0xa5c2c7);
        const bool near_west=deck.y>=45,near_east=deck.y<=43;
        prop_art(22.8,48,{"┌─┐",near_west?"│→│":"│○│","└┬┘"," │ "},near_west?0xa8dea1:0x668493);
        prop_art(49.3,42,{"┌─┐",near_east?"│←│":"│○│","└┬┘"," │ "},near_east?0xa8dea1:0x668493);
      }
      if(grid_.template_id==202&&(state_.adventure.discoveries&4)&&std::abs(state_.player.x-18)>3)
        world_art(18,42,{" ▄██▄ "," █  █ "," ▐██▌ "," ▐  ▌ "," ╱  ╲ "},0x3b4a51);
      world_art(4,42,{"┌───┐","│   │","│  ○│","│   │","└───┘"},d.stone);
      return;
    }
    if(grid_.template_id==300) {
      if(!(grid_.switch_flags&2))draw_dock_tram(137,40);
      world_art(137,40+5*aspect_*scale_,{"══════════════════════════════════","  ·   ·   ·   ·   ·   ·   ·   ·"},d.stone);
      world_art(94,29,{"     ╭───╮","═════╡ ◉ ╞═════","     ╰─┬─╯","       │","       │"},d.stone);
    } else if(grid_.template_id==301) {
      world_art(4,44,{"╭──────────────────╮",tr("│↑ NIE PRZEWRACAĆ ↑│","│ ↑ KEEP UPRIGHT ↑ │"),"╰──────────────────╯"},d.accent);
      world_art(192,21,{"     ╔════════════╗","═════╣ ░░░░░░░░░░ ╠═════","     ║    P 01    ║","     ╚════╤══╤════╝","          │  │"},d.stone);
    } else if(grid_.template_id==302) {
      for(auto [x,y]:{std::pair{56.,40.},std::pair{114.,34.}})
        world_art(x,y,{"   ╭──────────────╮","═══╡  ╭────────╮  ╞═══","   │  │ ╲ │ ╱  │  │","   │  │ ─ ◉ ─  │  │","   │  │ ╱ │ ╲  │  │","   │  ╰────────╯  │","   ╰──────┬───────╯","          ║"},d.stone);
    }
    if(grid_.room_role==iceberg::RoomRole::Settlement&&grid_.district==1) {
      draw_scenery_pipe({{0,37.6},{21,37.6},{21,33.6},{40.2,33.6},{40.2,40}},0x626c73);
      draw_scenery_pipe({{48,43},{48,32},{65,32},{65,36},{94,36},{94,49}},0x606970);
      back_facade(3+3*scale_,42+12*aspect_*scale_,32,12,0x362627);
      world_art(3,42,{"   ┌──────────────────────────────┐","   │     CIEPŁOWNIA ŁAZARZ        │","   ├──────────────────────────────┤","   │ ▤▤▤▤  ▤▤▤▤  ▤▤▤▤  ▤▤▤▤       │","   │                              │","   │  ╭───────────────╮   ╭────╮  │","   │  │   ◴     ◷     │   │ ░░ │  │","   │  │ ──╪─────╪──   │   │ ░░ │  │","   │  ╰───────────────╯   ╰────╯  │","   │                 ╭──────╮     │","   │   ▣▣▣           │      │     │","   └─────────────────┴──────┴─────┘"},0x9b775c);
      world_art(3+8*scale_,42+3*aspect_*scale_,{"▤▤▤▤  ▤▤▤▤  ▤▤▤▤  ▤▤▤▤"},0xd79c61);
      world_art(38,36,{"      ╭──────────────────╮","══════╡ ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒ ╞══════","      │  ╭──────╮        │","      │  │  ◉   │        │","      │  ╰──────╯        │","      ╰──┬─────────┬─────╯","         ║         ║","         ║         ║","         ║         ║"},d.stone);
      world_art(64,43,{"╔════════════════════╗","║  ▣   ▣   ▣   ▣     ║","╚═══════════╤════════╝","            │","            │"},d.stone);
      world_art(12,47,{"╔══════════╗",tr("║ DYŻURNY  ║","║ OPERATOR ║"),"╚══════════╝"},d.light);
      return;
    }
    if(grid_.room_role==iceberg::RoomRole::Settlement) {
      world_art(3,39,{
        "       ╱──────────────────╲", "  ╔═══╧════════════════════╧═══╗", "  ║  ╭────╮  ╭────╮  ╭────╮    ║",
        "  ║  │ ░░ │  │ ░░ │  │ ░░ │    ║", "  ║  ╰────╯  ╰────╯  ╰────╯    ║", "  ╠════════════════════════════╣",
        "  ║         P O C Z T A        ║", "  ║  ╭────╮  ╔════╗  ╭────╮    ║", "  ║  │ ▤▤ │  ║    ║  │ ▤▤ │    ║",
        "  ║  ╰────╯  ║  ○ ║  ╰────╯    ║", "  ╚══════════╩════╩════════════╝"},d.stone);
      world_art(22,38,{"  ╭────────────╮","  │  11½   ▯   │","  │ ░░░░░░░░░░ │","  ╰──┬──────┬──╯","     │      │"},d.stone);
      world_art(38,33,{"         ╱╲", "   ┌────╱──╲────┐", "   │  ▤▤    ▤▤  │", "   ├────────────┤", "   │  ╭──╮  ▤▤  │", "   │  │  │      │", "   └──┴──┴──────┘"},d.stone);
      world_art(58,38,{"  ╭──────────────╮","  │ ░░░░  ░░░░   │","  │ ░░░░  ░░░░   │","  ├──────────────┤","  │    ○   ▤▤    │","  ╰──────────────╯"},d.stone);
      world_art(31,32,{"┬─────────┬─────────┬─────────┬","│ ▒▒  ▒▒  │ ▒▒▒ ▒▒  │ ▒▒▒ ▒▒ │","  ▒▒  ▒▒    ▒▒▒ ▒▒    ▒▒▒ ▒▒"},0x6d6170);
      if(state_.adventure.quests[5]==3)world_art(69,45,{"♧ ❧ ♧ ❧ ♧","▔▔▔▔▔▔▔▔▔"},0xb8dfb7);
      world_art(68,42,{"   ▄▄▄      ▄▄▄", "  ▐▤▤▤▌    ▐▤▤▤▌", "══╧═══╧════╧═══╧══"},d.stone);
      world_art(12,42,{"╔════════════╗",tr("║ DYŻUR  24h ║","║ ON DUTY 24h║"),"╚════════════╝"},d.light);
    } else {
      draw_room_identity();
      if(grid_.room_role==iceberg::RoomRole::Finale)
        world_art(55,32,{"      ╭──────────────╮","══════╡ ▓▓▓▓▓▓▓▓▓▓▓▓ ╞══════","      │   ╭────╮     │","      │   │ ◉  │     │","      │   ╰────╯     │","      ╰───┬────┬─────╯","          │    │","          │    │"},d.stone);
    }
  }
#include "iceberg_effects.hpp"
  void draw_crown_core_hatch(uint32_t signal) {
    const auto core=crown_core_area(state_.crown.hits);
    const auto [left,top]=screen(core.left(),core.top());
    const auto [right,bottom]=screen(std::nextafter(core.right(),core.left()),
                                     std::nextafter(core.bottom(),core.top()));
    frame(top,left,right-left+1,bottom-top+1,signal);
    const uint32_t glow=int(state_.elapsed*12)%2?0x224747:0x294f50;
    for(int y=std::max(4,top);y<=std::min(rows_-4,bottom);++y)
      for(int x=std::max(0,left);x<=std::min(cols_-1,right);++x)
        buffer_[y][x].background=glow;
    paint_text((top+bottom)/2,(left+right)/2-1,"▶█◀",0xd4faf3,true);
  }

  void draw_crown_sentinel() {
    const auto &boss=state_.crown;
    const auto beat=crown_beat(boss);
    const bool stopped=boss.hits>=3, exposed=beat==CrownBeat::Exposed;
    const bool warning=beat==CrownBeat::Warning, strike=beat==CrownBeat::Strike;
    const bool airlock=stopped&&boss.airlock_open;
    const double raise=boss.hits==2?3.6*std::min(1.,boss.time/.48):0.;
    const double motion=stopped?.7:std::sin(state_.elapsed*5)*.28-raise;
    const uint32_t shell=stopped?0x788996:0xc8cedf;
    const uint32_t signal=stopped?0x596675:exposed?0x88e6dc:warning||strike?0xf48672:0xe4b872;
    for(int side:{-1,1}) {
      const double center=27.+side*15.5;
      prop_art(center,47.9,{"╔╧╧╧╧═╗","║▥▥▥▥ ║","║ ● ● ║","╠═════╣",
        "║ ▥▥▥ ║","║ ╎ ╎ ║","║ ▒▒▒ ║","╚═════╝"},0x405267);
      const double arm=27.+side*(4.7+((warning||strike)?.6:0.));
      prop_art(arm,46.55+motion,side<0?
        std::vector<std::string>{"╭═══╤╤╤","│░░░└┴┴","╰╥╥╥╮  "," ╵╵╵╵  "}:
        std::vector<std::string>{"╤╤╤═══╮","┴┴┘░░░│","  ╭╥╥╥╯","  ╵╵╵╵ "},shell);
      world_text(center-.4,44.1,stopped?"○ ○":warning||strike?"● ▣":"● ○",signal);
    }
    world_art(18.6,33.4,{"╔═════════════════════════════════════════╗",
      "║▤▤▤▤ ╭────┴────╮    │    ╭────┴────╮ ▤▤▤▤║",
      "║ ▥▥  │ ▒▒▒▒▒▒▒ │   ╭┴╮   │ ▒▒▒▒▒▒▒ │  ▥▥ ║",
      "╨─────┴─────────┴───╨─╨───┴─────────┴─────╨"},0x526275);
    for(double y=36.6;y<41.5+motion;y+=.8)
      world_text(26.3,y,stopped?"  ╷ ":" │╎│",0x617384);
    world_text(26.3,35.1,warning||strike?" ▣╳▣":exposed?" ▪◈▪":" ▪□▪",signal);
    prop_art(27,47.8+motion,{"          ╷ ╷          ","     ╔════╧═╧════╗     ",
      "╭─┬──╣ ▓▓     ▓▓ ╠──┬─╮","│ ╞══╣ ▒ ╔═══╗ ▒ ╠══╡ │",
      "╰─┘  ║   ║   ║   ║  └─╯","     ║ ▤ ╚═══╝ ▤ ║     ",
      "     ╚═╤═══════╤═╝     ","      ╱╵       ╵╲      "},shell);
    if(exposed&&!stopped)draw_crown_core_hatch(signal);
    else world_art(26.25,44.9+motion,{stopped?"─╳─":strike?"╳▓╳":"[▪]"},signal);
    if(airlock) {
      for(double y=34;y<48;y+=.8)world_text(47.8,y,"│░│",0x99dad7);
    }
    if(stopped||(!warning&&!strike))return;
    const uint32_t hazard=strike?0xf78677:0xe4b872;
    const auto attacks=crown_attack_areas(boss);
    // Keep the beam legible where the two attacks overlap.
    for(auto attack=attacks.rbegin();attack!=attacks.rend();++attack) {
      const auto &area=*attack;
      if(area.w<=0.)continue;
      const auto [left,top]=screen(area.left(),area.top());
      const auto [right,bottom]=screen(std::nextafter(area.right(),area.left()),
                                       std::nextafter(area.bottom(),area.top()));
      if(area.h>2.) {
        const int center=(left+right)/2;
        if(top>4&&top<rows_-2&&center>=0&&center<cols_)
          paint_text(top-1,center,warning?"▼":"┬",hazard);
        const int pulse=int(state_.elapsed*26);
        for(int y=std::max(4,top);y<=std::min(rows_-4,bottom);++y)
          for(int x=std::max(0,left);x<=std::min(cols_-1,right);++x) {
            const bool edge=x==left||x==right;
            if(strike)paint_text(y,x,edge?"║":((pulse+x+y)&1?"▓":"░"),hazard);
            else if(edge||x==center)paint_text(y,x,"┆",hazard);
          }
      } else {
        const uint32_t ground_glow=strike?0x652e31:0x443522;
        const auto [emitter,unused]=screen(27.,area.top());
        const int pulse=int(boss.time*36.);
        for(int y=std::max(4,top);y<=std::min(rows_-4,bottom);++y)
          for(int x=std::max(0,left);x<=std::min(cols_-1,right);++x) {
            buffer_[y][x].background=ground_glow;
            const int wave=std::abs(x-emitter)-pulse;
            if(y==top) {
              const char *crest=strike?(wave%5==0?"╱":"≈"):(wave%7==0?"▴":"╌");
              paint_text(y,x,x==left?"┌":x==right?"┐":crest,hazard);
            } else if(x==left||x==right) {
              paint_text(y,x,"│",hazard);
            } else if(strike&&wave%5==0) {
              paint_text(y,x,"░",hazard);
            }
          }
      }
    }
  }
  void draw_blackout() {
    const auto &wave=state_.blackout;
    const int edge=screen(wave.front,0).first;
    const double time=state_.elapsed;
    const auto &district=iceberg::Districts[size_t(grid_.district)];
    const uint32_t rim=wave.relief>0.?0x86ffe2:blend_light(district.accent,0xff654b,wave.intensity(state_.player.x));
    // Cut the lights in vertical strips. Keep the solid silhouette of the street.
    for(int y=4;y<rows_-3;++y) {
      const int lag=(y*37+int(time*8))%7;
      const int end=edge-lag/3;
      for(int x=0;x<std::min(cols_,end);++x) {
        auto &cell=buffer_[y][x];
        const bool trace=(x*13+y*23+int(time*10))%41==0;
        const uint32_t ink=cell.material?0x162033:0x080e1b;
        cell={trace?"─":" ",Color::Default,false,false,0,trace?0x3f435au:0u,ink};
      }
      if(end>=0&&end<cols_) {
        structure_cell(end,y,lag<2?"╢":lag<5?"┃":"┆",rim,0x141628);
        if(lag==1&&end+2<cols_)paint_text(y,end+1,"╴·",rim);
      }
    }
  }
  void draw_iceberg_world() {
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    for(int y=0;y<play_rows_;++y)for(int x=0;x<cols_;++x) {
      auto cell=world_cell(x,y);
      if(!cell.background)cell.background=iceberg_light(state_.camera_x+x*scale_,state_.camera_y+y*aspect_*scale_);
      buffer_[y+4][x]=std::move(cell);
    }
    draw_district_materials();
    // Let the background reach the exposed portions of a partial tile.
    // Restore the exact coverage before rigging and gameplay are drawn.
    struct Cutout { Cell *target; Cell terrain; };
    std::vector<Cutout> cutouts;
    for(int y=4;y<rows_-3;++y)for(auto &cell:buffer_[y])
      if(cell.material&&cell.braille_mask!=255) {
        const auto bg=cell.background;
        cutouts.push_back({&cell,std::move(cell)});
        cell={" ",Color::Default,false,false,0,0,bg};
      }
    draw_quay_depth();
    draw_quay_transit();
    draw_shipyard();
    draw_district_depth();
    draw_service_interior();
    for(auto &[target,terrain]:cutouts) {
      terrain.background=target->background;
      *target=std::move(terrain);
    }
    draw_walkway_supports();
    if(grid_.district==1)for(const auto &vent:grid_.pulses)draw_vent_feed(vent);
    draw_ferry_channel();
    for(auto [x,y]:grid_.refills)draw_supply_drop(x,y);
    draw_contact_shadow();
    draw_landing_dust();
    draw_iceberg_landmarks();
    draw_expedition_infrastructure();
    if(grid_.template_id==iceberg::BreakwaterSurvey) {
      for(int i=0;i<3;++i) {
        const double x=28.+i*43.;
        const double y=54.+.25*std::sin(state_.elapsed*3.+i);
        const bool lit=i<2;
        prop_art(x,y,{"   ╷   ",lit?"  ╱◆╲  ":"  ╱◇╲  ","╞═╧═╧═╡"," ╲▓▓▓╱ "},
          lit?0xe9b26c:0x62838e);
        if(!lit&&(grid_.switch_flags&1))world_text(x+.8,y-1.1,"⚑",0x88e6dc);
      }
    }
    if(grid_.district==3)draw_archive_drawers();
    if(grid_.district==4) {
      for(const auto &platform:grid_.platforms)if(platform.chute_leaf)draw_leaf_chute(platform);
      draw_garden_ice();
      for(size_t i=0;i<grid_.vines.size();++i)
        draw_swing_vine(grid_.vines[i],state_.player.vine==int(i));
    }
    for(size_t i=0;i<grid_.tows.size();++i)
      draw_crown_tow(grid_.tows[i],state_.player.vine==int(grid_.vines.size()+i));
    if(grid_.district==1)for(const auto &jet:grid_.air_fields) {
      if(jet.turbine) {
        draw_heatworks_turbine(jet);
        continue;
      }
      if(grid_.room_role==iceberg::RoomRole::Traverse) {
        draw_expedition_steam_lift(jet);
        continue;
      }
      double x=jet.area.x, bottom=jet.area.bottom(), strength=jet.strength(state_.elapsed);
      world_art(x,bottom,{"╔╧╧╧╧╧╗","╚══╤══╝","╭──┴──╮","│ ◴   │","╞═════╡","│░░░░░│","╰─┬─┬─╯"},d.accent);
      for(int k=0;k<12;++k) {
        double rise=std::fmod(state_.elapsed*.75+k/12.,1.);
        if(rise>strength)continue;
        world_art(x+jet.area.w*(.4+.35*std::sin(k*3.+rise*6)),bottom-rise*jet.area.h,
          {rise>.65?"∿":k%2?"╰∿":"∿╯"},strength>.6?0xc6b9ab:d.stone);
      }
    }
    for(size_t i=0;i<grid_.sweets.size();++i)if(!state_.collected[i]) {
      auto [x,y]=grid_.sweets[i];token_art(x,y,d.accent);
    }
    for(size_t i=0;i<grid_.refills.size();++i) {
      auto [x,y]=grid_.refills[i];refill_art(x,y,state_.refill_cooldown[i]>0);
    }
    for(size_t i=0;i<grid_.platforms.size();++i) {
      const auto &platform=grid_.platforms[i];
      const auto r=platform.at(state_.elapsed);
      if(platform.icy){draw_reservoir_floe(r,platform.crack_age(state_,i,state_.elapsed));continue;}
      if(platform.fragile&&grid_.district==3) {
        draw_archive_glass(r,platform.crack_age(state_,i,state_.elapsed));
        continue;
      }
      if(platform.rime_shelf) {draw_rime_shelf(r,platform.crack_age(state_,i,state_.elapsed));continue;}
      if(platform.fragile&&grid_.district==5){draw_crown_rib(r,platform.crack_age(state_,i,state_.elapsed));continue;}
      if(platform.fragile){draw_fragile_planter(r,platform.crack_age(state_,i,state_.elapsed));continue;}
      if(platform.tram) {
        if(grid_.district==3)draw_archive_stack_shuttle(platform,r);
        else draw_estate_tram(platform,r);
        continue;
      }
      if(platform.clothesline) {
        if(grid_.template_id==511)draw_drying_posts(r);
        draw_estate_clothesline(r,i);
        continue;
      }
      if(platform.estate_balcony){draw_estate_balcony(platform,r);continue;}
      if(platform.archive_rack){draw_archive_rack(platform,r);continue;}
      if(platform.archive_trolley){draw_archive_trolley(r);continue;}
      if(platform.cargo_hoist){draw_heatworks_hoist(platform,r);continue;}
      if(platform.pressure_piston){draw_pressure_piston(platform,r);continue;}
      if(platform.harbor_sling) {
        if(platform.dx!=0.)draw_freight_trolley(platform,r);
        else draw_harbor_sling(platform,r);
        continue;
      }
      if(quay_ferry(i)){draw_quay_ferry(i,r);continue;}
      if(grid_.template_id==50||platform.chute_leaf){draw_leaf_ferry(platform,r);continue;}
      if(platform.irrigation_scoop){draw_irrigation_scoop(r);continue;}
      if(platform.swing_length>0.){draw_hanging_planter(platform,r);continue;}
      if(platform.seed_tray) {
        draw_seed_tray_frame(platform);
        draw_seed_tray(r);
        continue;
      }
      if(grid_.template_id==57){draw_irrigation_bucket(platform,r);continue;}
      if(grid_.district==2&&std::abs(platform.dx)>2.) {
        draw_estate_tram(platform,r);
        continue;
      }
      if(grid_.district!=5)draw_deck_rigging(platform,r);
      draw_work_deck(r);
    }
    for(size_t i=0;i<grid_.springs.size();++i) {
      const auto &spring=grid_.springs[i];
      if(grid_.template_id==500||grid_.template_id==507)draw_quay_launch(spring,i);
      else if(spring.awning)draw_estate_awning(spring,i);
      else if(spring.push_x!=0)draw_post_launcher(spring);
      else if(grid_.template_id==48||grid_.template_id==59)draw_launch_bloom(spring,i);
      else if(grid_.district==4)draw_garden_pod(spring);
      else draw_coil_spring(spring,i);
    }
    for(size_t i=0;i<grid_.checkpoint_points.size();++i) {
      auto [x,y]=grid_.checkpoint_points[i];
      draw_signal_lamp(x,y+kPlayerHeight,int(i)<=state_.checkpoint);
      if(int(i)==state_.checkpoint&&state_.adventure.lamp_left>0) {
        double radius=(.8-state_.adventure.lamp_left)*5;
        world_text(x-radius,y-1.2,"·",d.light);world_text(x+radius,y-1.2,"·",d.light);
        world_text(x,y-1.2-radius*.5,"⠂",d.light);
      }
    }
    draw_exit_bay();
    if(state_.parcel.job!=Dispatch::Job::None) {
      const auto &job=state_.parcel;
      const double row=aspect_*scale_;
      if(!job.delivered&&!job.carrying)
        world_art(6.,grid_.spawn_y+kPlayerHeight-2*row,{"╒╤╕","╘╧╛"},0xffc567);
      world_art(42.,grid_.goal.bottom()-3*row,{"╭─╮",job.delivered?"│◆│":"│◇│","╧═╧"},
                job.delivered?0x83f4d8:0xffc567);
    }
    if(iceberg::circuit_room(grid_.template_id)) {
      for(int i=0;i<int(state_.collected.size());++i)
        world_text(44.+(i-1)*scale_,grid_.goal.bottom()-7.,state_.collected[i]?"◆":"◇",
                   state_.collected[i]?0xffce70:0x9caab5);
    }
    for(const auto &gate:grid_.gates) {
      bool closed=(grid_.switch_flags&gate.flag)!=gate.flag;
      const auto &v=state_.adventure;
      double left=closed?1.:((gate.flag&v.machinery_changed)&&v.machinery_left>0?std::max(0.,1-(v.machinery_duration-v.machinery_left)/.7):0.);
      draw_shutter(gate,left);
    }
    for(const auto &pulse:grid_.pulses) {
      if(pulse.kind==PulseKind::Flytrap)draw_flytrap(pulse);
      else if(pulse.kind==PulseKind::Masonry)draw_falling_masonry(pulse);
      else if(pulse.kind==PulseKind::Scanner)draw_archive_scanner(pulse);
      else if(pulse.kind==PulseKind::Surge)draw_harbor_surge(pulse);
      else if(pulse.kind==PulseKind::Arc)draw_basement_arc(pulse);
      else draw_pulse_vent(pulse);
    }
    for(size_t i=0;i<grid_.enemies.size();++i)if(!state_.defeated[i]) {
      draw_dock_patrol(grid_.enemies[i]);
    }
    for(const auto &node:grid_.interactions) {
      const auto area=node.at(grid_.platforms,state_.elapsed);
      double x=area.x,y=area.bottom();
      if(node.kind==InteractionKind::Npc||node.kind==InteractionKind::Rescue) {
        if(node.kind==InteractionKind::Rescue&&(grid_.switch_flags&(grid_.template_id==310?8:2)))continue;
        if(grid_.template_id==13&&node.id==1&&!grid_.platforms.empty()&&grid_.platforms.front().cargo_hoist)
          draw_heatworks_relay(node.area.right()+.4,y,grid_.platforms.front());
        auto [sx,sy]=screen(x,y-.001);++sy;
        resident_sprite(node.id,sx,sy);
      } else if(node.kind==InteractionKind::SideStory) {
        draw_side_prop(node,x+area.w*.5,y);
      } else if(node.kind==InteractionKind::Secret&&node.id==iceberg::UnnumberedFloor) {
        prop_art(x+area.w*.5,y,{"╔═════╗","║│   │║","║│   ○║","║│   │║","╚═════╝"},0x746e62);
      } else if(node.kind==InteractionKind::Secret&&node.id==iceberg::NightPlatform) {
        prop_art(x+area.w*.5,y,{"╔══11═╗","║▤   ║","║▤   ┆","║▤   ┆","╚╤═══╝"},0x93886b);
      } else if(node.kind==InteractionKind::DockWorker) {
        draw_dock_worker(x,y,std::fmod(state_.adventure.presentation_time+node.id,2.4));
      } else if(node.kind==InteractionKind::Carry) {
        if(!(grid_.switch_flags&1))world_art(x,y-2.4,{"╭─↑─╮","│ ▯ │","╰───╯"},d.accent);
      } else if(node.kind==InteractionKind::Evidence) {
        if(!(grid_.switch_flags&4))prop_art(x+1.5,y,{"╭─────╮","│┌─┬─┐│","│├─┘ ││","│└───┘│","╰─────╯"},d.light);
      } else if(node.kind==InteractionKind::Epilogue) {
        bool done=grid_.switch_flags&(uint64_t(1)<<node.id);
        if(node.id==0)draw_seed_bed(x+1.5,y,done);
        else prop_art(x+1.5,y,{"╭─────╮","│▤▤▤▤▤│","╰─────╯"},done?d.light:d.accent);
      } else if(node.kind==InteractionKind::Deliver) {
        world_art(x,y-3.2,{"╭─────╮","│ ▥▥▥ │","│  ▱  │","╰─────╯"},d.accent);
      } else if(node.kind==InteractionKind::RouteChoice) {
        prop_art(x+node.area.w*.5,y,{"╭─B─╮","│   │","│ ↗ │","│   │","╰───╯"},0x91d4ce);
      } else if(node.kind==InteractionKind::Outfitter) {
        prop_art(x+area.w*.5,y,{"╭───────────╮",tr("│   SPRZĘT  │","│   GEAR    │"),
          "╞╤═╤═╤═╤═╤═╡","│ ♧ ▥  ◆    │","╘═╧═══════╧═╛"},0xbea181);
      } else if(node.kind==InteractionKind::Board) {
        prop_art(x+node.area.w*.5,y,{"╭─────╮","│ ≋≋≋ │","│ ≋≋  │","╰┬───┬╯"," │   │ "},d.accent);
      } else if(node.kind==InteractionKind::SurveyChart) {
        const bool marked=grid_.switch_flags&1;
        prop_art(x+node.area.w*.5,y,{"  ╭─────────╮"," ╱ ≈≈ ≋ "+std::string(marked?"⚑":"◇")+" ╱",
          "╞═════════╡"," ╲│     │╱ ","  ╵     ╵  "},marked?0x88e6dc:0xe4c696);
      } else if(node.kind==InteractionKind::Valve) {
        const uint64_t flag=uint64_t(1)<<node.id;
        if(const auto *belt=grid_.belt_relay(flag)) {
          const bool right=belt->speed_at(grid_.switch_flags)>0;
          prop_art(x+node.area.w*.5,y,{"╔═╗",right?"║→║":"║←║","╚╤╝"," ╵ "},0xa0d6df);
        } else if(grid_.district==3&&!grid_.growth.empty()) {
          const bool open=grid_.switch_flags&flag;
          prop_art(x+node.area.w*.5,y,{"╭───╮",open?"│ ▸▸│":"│ ⊗ │","╞═╤═╡","  ╨  "},
                   open?0xabc9e4:0xf0a277);
        } else valve_art(x+node.area.w*.5,y,bool(grid_.switch_flags&flag));
      }
      else if(node.kind==InteractionKind::Note) {
        if(node.id!=12||grid_.template_id!=202)sign_art(x+node.area.w*.5,y,node.id,d.light);
      }
      else if(node.kind==InteractionKind::Task) {
        bool done=(state_.adventure.task_items[size_t(node.detail/64)]&(uint64_t(1)<<(node.detail%64)))||
          (node.id==0&&iceworld::harbor_v4_room(grid_.template_id)&&(grid_.switch_flags&(uint64_t(1)<<20)));
        if(done&&node.id!=1&&node.id!=2&&node.id!=3&&node.id!=7)continue;
        task_art(node,done);
      } else if(node.kind==InteractionKind::Shortcut||node.kind==InteractionKind::Replay||node.kind==InteractionKind::Return)world_text(x,y-2,"╭↶─╮",d.accent);
      else if(node.kind==InteractionKind::Secret&&node.id==1)world_art(x,y-2,{"╭─╮","│▥│","╰┬╯"},d.stone);
      else if(node.kind==InteractionKind::Secret&&node.id==2)prop_art(x+area.w*.5,y,{"┌──┐","│ 7│","└──┘"},d.stone);
    }
    draw_machinery_reaction();
    if(state_.blackout.enabled)draw_blackout();
    draw_water_splash();
    if(grid_.template_id==iceberg::CrownSentinel)draw_crown_sentinel();
    // Compose both couriers in world space before foreground rails and UI.
    // The local courier keeps priority when the two land on the same spot.
    if(partner_) {
      const auto &other=partner_->player;
      const auto [x,y]=screen(other.x,other.y+kPlayerHeight-.001);
      courier_sprite(x,y+1,0x55b8cc,*partner_,true);
    }
    const auto &p=state_.player;
    auto [px,feet]=screen(p.x,p.y+kPlayerHeight-.001);++feet;
    courier_sprite(px,feet,courier_cap(),state_);
    draw_ferry_foreground();
    if(state_.parcel.carrying&&!grid_.dash_locked())
      world_text(p.x,p.y-.8,state_.parcel.stamped?"▣":"▤",0xffc567);
    if(grid_.dash_locked()){world_text(p.x+.5,p.y-.8,"╭─╮",d.accent);world_text(p.x+.5,p.y,"╰↑╯",d.accent);}
    if(state_.adventure.pickup_left>0) {
      const auto &v=state_.adventure;double progress=std::clamp(1-v.pickup_left/.65,0.,1.);
      if(v.pickup_kind==8) {
        double y=p.y-1.-progress*1.7;
        token_art(p.x+.5,y-.5,d.accent);
      } else if(v.pickup_kind==1||v.pickup_kind==7) {
        world_text(v.pickup_x,v.pickup_y-1.2,int(progress*8)%2?"╲│╱":" ╷ ",d.accent);
        world_text(v.pickup_x,v.pickup_y-.4,int(progress*8)%2?"─◉─":"╶⊕╴",d.accent);
        world_text(v.pickup_x,v.pickup_y+.4,int(progress*8)%2?"╱│╲":" ╵ ",d.accent);
      } else {
        double travel=std::clamp((progress-.25)/.75,0.,1.);
        double fraction=v.pickup_kind==9?1-travel:travel;
        double x=v.pickup_x+(p.x+.3-v.pickup_x)*fraction;
        double y=v.pickup_y+(p.y+.5-v.pickup_y)*fraction-std::sin(travel*3.14159)*1.4;
        if(progress<.85){world_text(x-.4,y-.8,"╭─╮",d.accent);world_text(x-.4,y,"╰╳╯",d.accent);}
        else {world_text(x-.4,y-.8,"╲ ╱",d.accent);world_text(x-.4,y,"╱ ╲",d.accent);}
      }
    }
  }
  void draw_iceberg_inspection() {
    const auto &v=state_.adventure;
    auto layout=iceberg::inspection_layout(v.inspect_title,v.inspect_body,cols_,rows_,
      v.inspect_art==iceberg::InspectionArt::Achievement);
    const bool award=v.inspect_art==iceberg::InspectionArt::Achievement;
    const auto accent=award&&v.inspect_detail?0xffd17du:0x9dd4ddu;
    frame(0,0,cols_,rows_,award?accent:0x8c7559u);
    paint_text(1,2,award?v.inspect_icon+" "+(v.inspect_detail?
      tr("RZADKIE OSIĄGNIĘCIE","RARE ACHIEVEMENT"):tr("OSIĄGNIĘCIE","ACHIEVEMENT")):
      tr("OGLĘDZINY","INSPECT"),accent,true);
    for(size_t i=0;i<layout.title.size();++i)paint_text(3+int(i),2,layout.title[i],0xf5cd79,true);
    auto art=iceberg::inspection_art(v.inspect_art,v.inspect_detail);
    if(award)art={"╭─────╮","│  "+v.inspect_icon+"  │","╰─┬─┬─╯","  ╰─╯"};
    for(size_t y=0;y<art.size();++y) {
      auto line=glyphs(art[y]);
      for(size_t x=0;x<line.size();++x) {
        uint32_t color=line[x]=="░"?0x716352:line[x]=="█"||line[x]=="▌"||line[x]=="▐"?0xd8ae76:0xcfc2a7;
        if(v.inspect_art==iceberg::InspectionArt::Character)color=iceberg::Npcs[size_t(std::clamp(v.inspect_detail,0,7))].color;
        paint_text(layout.art_y+int(y),layout.art_x+int(x),line[x],color);
      }
    }
    int page=layout.page_at(v.inspect_offset);
    for(int i=0;i<layout.text_rows;++i) {
      int at=page*layout.text_rows+i;if(at>=int(layout.body.size()))break;
      paint_text(layout.text_y+i,layout.text_x,layout.body[size_t(at)],0xeee7d6);
    }
    if(layout.pages>1)paint_text(1,cols_-9,std::to_string(page+1)+" / "+std::to_string(layout.pages),0x9dd4dd);
    paint_text(rows_-2,2,page+1<layout.pages?tr("E dalej · B zamknij","E next · B close"):tr("B / E / ENTER — zamknij","B / E / ENTER — close"),0xe4ad68);
  }
  std::string restart_title() const {
    return state_.adventure.selected==1?tr("ZACZĄĆ OD NOWA?","START OVER?"):
      tr("ZASTĄPIĆ ZAPIS?","REPLACE SAVED RUN?");
  }
  std::string restart_warning() const {
    return state_.adventure.selected==3?
      tr("Zastąpi to zapisaną próbę.","This replaces your saved trial."):
      tr("Zastąpi to zapisaną wyprawę.","This replaces your saved expedition.");
  }
  void draw_profile_picker() {
    const auto &v=state_.adventure;
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    const int edge=cols_<76?0:std::max(5,(cols_-70)/2);
    const int width=cols_-2*edge;
    auto line=[&](int y,const std::string &label,uint32_t color,bool bold=false) {
      int x=edge+2;
      for(const auto &glyph:glyphs(label)) {
        if(x>=edge+width-2)break;
        paint_text(y,x++,glyph,color,bold);
      }
    };
    frame(0,edge,width,rows_,d.stone);
    if(v.save_picker) {
      line(2,tr("ZAPISY GRY","SAVE SLOTS"),d.accent,true);
      for(int i=0;i<int(v.slot_status.size());++i) {
        const int status=v.slot_status[size_t(i)];
        const auto label=(v.picker_choice==i?"▸ ":"  ")+std::to_string(i+1)+
          (i+1==v.save_slot?" * ":"   ")+(status==1?tr("Zapisany","Saved"):status==2?tr("Nieczytelny","Unreadable"):tr("Pusty","Empty"));
        line(5+i*2,label,v.picker_choice==i?d.accent:d.light);
      }
      line(12,(v.picker_choice==3?"▸ ":"  ")+tr("4 Przegląd zmian","4 Debug tour"),v.picker_choice==3?d.accent:d.light);
    } else {
      const int count=int(iceberg::DebugTour.size());
      const auto &stop=iceberg::DebugTour[size_t(v.picker_choice)];
      line(2,tr("PRZEGLĄD ZMIAN ","DEBUG TOUR ")+std::to_string(v.picker_choice+1)+"/"+std::to_string(count),d.accent,true);
      line(3,tr("Przegląd nie zapisuje postępu.","Tour progress is never saved."),d.light);
      const int room_width=width-4;
      const auto title_for=[&](const iceberg::TourStop &sample) {
        const auto &label=*sample.title.pl?sample.title:iceworld::pattern(sample.room).name;
        return label.get(v.language);
      };
      const int visible=std::min(iceberg::tour_page_size(rows_),count);
      const int first=std::clamp(v.picker_choice-visible/2,0,count-visible);
      tour_rows_={first,visible,4,edge+1,edge+width-2};
      for(int i=first;i<first+visible;++i) {
        const auto &sample=iceberg::DebugTour[size_t(i)];
        const bool chosen=i==v.picker_choice;
        const int y=4+i-first;
        if(chosen)paint_text(y,edge+1,"▸",d.accent);
        auto title=title_for(sample);
        const auto chars=glyphs(title);
        if(int(chars.size())>room_width) {
          title.clear();
          for(int column=0;column<room_width-1;++column)title+=chars[size_t(column)];
          title+="…";
        }
        line(y,title,chosen?d.accent:d.light);
      }
      int y=rows_-7;
      const auto title=title_for(stop);
      // Keep each list item on one row so paging and tapping use the same cells.
      if(iceberg::cell_length(title)>room_width) {
        for(const auto &part:wrap(title,room_width))if(y<rows_-3)line(y++,part,d.accent);
      } else line(y++,iceberg::Districts[size_t(stop.district)].name.get(v.language),d.accent);
      for(const auto &part:wrap(stop.change.get(v.language),room_width))if(y<rows_-3)line(y++,part,d.light);
    }
    if(v.save_error||v.notice_left>0) {
      int y=rows_-4;
      for(const auto &part:wrap(v.save_error?save_failure_hint():v.notice,width-4))if(y<rows_-1)line(y++,part,d.accent);
    } else {
      if(v.tour_picker)line(rows_-8,tr("PgUp/PgDn · Str. · N Nowe","PgUp/PgDn · Page · N Latest"),d.light);
      if(v.tour_picker)line(rows_-3,tr("← Pierwsza · → Strażnik Korony","← First · → Crown Sentinel"),d.light);
      line(rows_-2,tr("↑↓ · ENTER wybierz · P wróć","↑↓ · ENTER select · P back"),d.accent);
    }
  }
  void draw_basement_arc(const PulseHazard &arc) {
    const auto &area=arc.area;
    const bool powered=arc.powered(grid_.switch_flags);
    const double time=state_.elapsed;
    const bool live=powered&&arc.active(time),warning=powered&&arc.warning(time);
    const uint32_t lamp=live?0xffdf92:warning?0xf3a75d:powered?0x9c725a:0x515655;
    prop_art(area.x,area.bottom(),{"╭╮","╘╛"},lamp);
    prop_art(area.right(),area.bottom(),{"╭╮","╘╛"},lamp);
    if(live) {
      const auto span=arc.damage_area(time);
      for(int i=0;i<5;++i) {
        const double x=span.x+(i+.2)*span.w/5.;
        const double flicker=(std::sin(time*43.+i*2.)+1.)*.5;
        world_text(x,span.y+flicker*span.h*.7,i%2?"╱":"≈",i%2?0xffd588:0xfff4d2);
      }
    } else if(warning) {
      world_text(area.x+area.w*.5,area.bottom()-2.5,"!",lamp);
      world_text(area.x+.4,area.bottom()-1.3,"·",lamp);
      world_text(area.right()-1.2,area.bottom()-1.3,"·",lamp);
    }
  }
  void draw_unnumbered_floor() {
    const double time=state_.elapsed;
    draw_scenery_pipe({{0,25},{41,25},{41,29},{106,29},{106,33},{145,33}},0x516266);
    draw_scenery_pipe({{18,25},{18,39},{21,39},{21,42}},0x697171);
    draw_scenery_pipe({{53,29},{53,38},{55,38},{55,45}},0x536165);
    draw_scenery_pipe({{91,29},{91,44},{87,44},{87,50.6}},0x536165);
    const bool cut=grid_.switch_flags&iceberg::BasementCircuitCut;
    for(const auto &[x,floor]:std::array<std::pair<int,int>,6>{{{14,45},{32,48},{56,48},{79,51},{103,51},{132,51}}}) {
      world_art(x-2,31,{"╔═══╗","╚═╤═╝"},0x617173);
      const double phase=std::fmod(time+x*.13,4.);
      if(cut&&x>=65) {
        world_text(x-1,32,"▪",0x945c57);
        continue;
      }
      const bool on=x<65||phase>.37;
      if(on) {
        world_text(x-1,32,"•••",x<65?0xc69e6e:0x907c62);
        for(int row=34;row<floor;row+=2) {
          const double spread=(row-31)*.28;
          world_text(x-spread,row,"·",0x514f47);
          world_text(x+spread,row,"·",0x514f47);
        }
      }
    }
    for(double x:{24.,43.,83.,118.})
      world_art(x,38,{"╔═══╗","║│││║","║│││║","║│││║","║│││║","╚═══╝"},0x434c50);
    const auto deck=grid_.platforms.front().at(time);
    draw_scenery_pipe({{71.5,29},{71.5,deck.y}},0x5a6262);
    const double drip=std::fmod(time,1.9);
    if(drip<1.4)world_text(108,33+12*drip*drip,drip>1.25?"∿":"╵",0x8aabae);
    const bool heard=state_.adventure.discoveries&iceberg::achievement_bit(iceberg::Achievement::WitnessTape);
    const bool near_end=state_.player.x>93&&state_.player.x<120;
    if(heard&&near_end&&std::fmod(time,6.1)<2.4)
      world_art(122,40,{" ▄▄ "," █▌ ","▐██▌"," ▌▐ "},0x373b3c);
    const auto &v=state_.adventure;
    if(v.night_left>0.&&cut) {
      const double pane=v.night_beat==1?122:v.night_beat==2?108:93;
      world_art(pane-1,41,{"  ▄▄   "," ▐██▌  "," ▐██▌▣ ","  ▌▐   "},0x343b42);
      world_text(pane+3,44,"▪",0x91694f);
    }
    world_art(133,40,{"╔═════╗","║ ▪ ▪ ║","║ ║ ║ ║","║ ║ ║ ║","║ ║ ║ ║","╚═════╝"},0x657578);
  }
  void draw_night_platform() {
    using iceberg::SideFlag;
    const auto &v=state_.adventure;
    const bool cleared=v.task_items[1]&iceberg::side_flag(SideFlag::PlatformCleared);
    const bool waited=v.task_items[1]&iceberg::side_flag(SideFlag::PlatformWaited);
    const auto t=state_.elapsed;
    draw_scenery_pipe({{2,30},{86,30},{86,39},{76,39}},0x49545e);
    for(int x:{8,28,48,68,87}) {
      world_art(x-2,31,{"╔═══╗","╚═╤═╝"},0x545d62);
      world_text(x-1,32,"▪▪▪",x==8||cleared?0xaf9566:0x79795c);
    }
    const auto [left,top]=screen(17,37);
    const auto [right,bottom]=screen(62,43);
    const int first_row=std::max(4,top),last_row=std::min(rows_-4,bottom);
    const int first_col=std::max(0,left),last_col=std::min(cols_-1,right);
    const auto glass_cell=[&](int row,int col,const std::string &glyph,uint32_t color) {
      put(row,col,{glyph,Color::Decor,false,false,0,color,0x141f28});
    };
    for(int row=first_row;row<=last_row;++row)
      for(int col=first_col;col<=last_col;++col) {
        if(row==top||row==bottom)
          glass_cell(row,col,"─",0x647481);
        else glass_cell(row,col,(col-left+row-top)%17==0?"╱":" ",0x2f4655);
      }
    const auto shadow=[&](double x,double y,uint32_t color) {
      const auto [col,head]=screen(x,y);
      const std::array<std::array<const char *,3>,3> shape{{
        {{"","▄",""}},{{"▐","█","▌"}},{{"╱","","╲"}}
      }};
      for(int y=0;y<int(shape.size());++y) {
        const int row=head+y;
        if(row<=top||row>=bottom||row<first_row||row>last_row)continue;
        for(int x=0;x<3;++x) {
          const int cell=col+x-1;
          const auto glyph=shape[size_t(y)][size_t(x)];
          if(*glyph&&cell>left&&cell<right)glass_cell(row,cell,glyph,color);
        }
      }
    };
    if(!cleared&&v.platform_reflection.size()>=11) {
      auto [x,y]=v.platform_reflection.front();
      if(x>=iceberg::PlatformGlassLeft&&x<iceberg::PlatformGlassRight)
        shadow(x,std::clamp(y-1.7,37.5,39.5),0x4f6773);
    }
    if(v.platform_listening&&v.platform_wait>1.) {
      const auto x=std::lerp(54.,38.,std::clamp((v.platform_wait-1.)/2.2,0.,1.));
      shadow(x,38.5,0x928878);
    }
    if(v.platform_shutter_open&&v.platform_shutter_time>=.8&&v.platform_shutter_time<iceberg::PlatformShutterWait) {
      const double approach=std::clamp((v.platform_shutter_time-1.7)/1.25,0.,1.);
      shadow(std::lerp(48.,60.,approach),38.3,0x726a63);
    }
    for(int x:{17,26,35,44,53,62}) {
      const int col=screen(x,37).first;
      if(col<first_col||col>last_col)continue;
      for(int row=first_row;row<=last_row;++row)
        glass_cell(row,col,row==top||row==bottom?"┼":"│",0x647481);
    }
    if(waited&&!cleared)world_text(36,40,"···  ───→",0xafa08c);
    const auto drip=std::fmod(t,2.5);
    if(drip<1.35)world_text(85,37.+6.*drip*drip,drip>.99?"∿":"╵",0x768789);
    if(v.platform_departure>0.) {
      const auto progress=1.-v.platform_departure/4.;
      for(int i=0;i<3;++i) {
        const double x=41.+progress*44.+i*4.;
        if(x<90.)world_text(x,42,i?"─":"◉",i?0x7d6557:0xc79d69);
      }
    }
  }
  void draw_side_prop(const Interaction &node,double x,double y) {
    using iceberg::SideStory;
    const auto type=SideStory(node.id);
    switch(type) {
      case SideStory::PlatformBoard: {
        const bool clear=state_.adventure.task_items[1]&iceberg::side_flag(iceberg::SideFlag::PlatformCleared);
        prop_art(x,y,{"╔═══════╗",clear?"║       ║":"║ 00:07 ║",clear?"║   ─   ║":"║ 11  ▪ ║","╚═══╤═══╝","    │"},0x9d9277);
        break;
      }
      case SideStory::PlatformBench:
        prop_art(x,y,{"╔══════╗","╞══════╡","┴      ┴"},0x87756e);break;
      case SideStory::PlatformShutter: {
        const auto &v=state_.adventure;
        const bool open=v.platform_shutter_open;
        prop_art(x,y,{"╔═════╗",open?"║     ║":"║═════║",open?"║  ▪  ║":"║═╧═══║","╠═════╣","╚═════╝"},open?0x75717b:0x6d6265);
        if(open&&v.platform_shutter_time>=iceberg::PlatformShutterWait)
          prop_art(x,y-1.1,{" ╭───╮ ","╭┴╮╷╭┴╮","╰ ╰┴╯ ╯"},0x98818a);
        break;
      }
      case SideStory::ArchiveLostProperty: {
        const auto flags=state_.adventure.task_items[1];
        const bool filed=flags&iceberg::side_flag(iceberg::SideFlag::LastCoatFiled);
        prop_art(x,y,{"╓───────╖","║ 11  ╷ ║",filed?"║ ▤  ▄▄ ║":"║    ╰╯ ║","╟───────╢","╙───────╜"},0x8e8a84);
        break;
      }
      case SideStory::PlatformSignal: {
        const bool clear=state_.adventure.task_items[1]&iceberg::side_flag(iceberg::SideFlag::PlatformCleared);
        prop_art(x,y,{"╔═══╗","║ ◉ ║","╚═╤═╝","  │","──┴──"},clear?0x9bba87:0xc49275);
        break;
      }
      case SideStory::HarborWhistle:
        prop_art(x,y,{"╔═══╗","║ ◉ ║","║──╸║","╚═╤═╝","  │"},0xa5a293);break;
      case SideStory::HeatGauge: {
        const double left=state_.adventure.pressure_test_left;
        prop_art(x,y,{"╭───╮",left>.3?"│ ↗ │":"│ ↙ │","╰─┬─╯","  ║"},0xc3a78d);
        if(left>0.)for(int i=0;i<5;++i) {
          const double age=std::fmod((2.8-left)*1.8+i*.22,1.);
          world_text(x+1.+age*2.+.35*std::sin(i),y-2.8-3.*age,age<.6?"°":"·",0xb6aa9a);
        }
        break;
      }
      case SideStory::EstateDoormat:
        prop_art(x,y,{"╱▒▒▒▒╲","▀▀▀▀▀▀"},0x9e7d76);
        break;
      case SideStory::GardenSeedPod: {
        const double left=state_.adventure.seed_pod_left;
        prop_art(x,y,{left>1.15?" ╰ ╯ ":" ╭◇╯ ","  ╱  ","  │╱ ","╞═╧═╡","╰───╯"},0xa99a65);
        if(left>0.)for(int i=0;i<11;++i) {
          const double age=iceberg::SeedPodBurstTime-left-.027*i;
          if(age<=0.)continue;
          const double fall=-3.8-(2.+i%3)*age+3.7*age*age;
          if(fall<-.2)
            world_text(x+(i-5)*age*.95,y+fall,i%3==0?"▪":"·",i%2?0xd8bb7b:0xc8ab87);
        }
        break;
      }
      case SideStory::GardenSeedDrawer:
        prop_art(x,y,{"╔══╤══╤══╗","║ ▪│ ▪│ ▪║","╚══╧══╧══╝"},0xb6a980);break;
      case SideStory::CrownViewer:
        prop_art(x,y,{"     ◢═╗","◢═══╝◢╝","╚═╤═╝","  ║"," ─╨─"},0xa6b4be);break;
      case SideStory::HarborStub:
        prop_art(x,y,{"╭─────╮","│ 11▤ │","╰──┬──╯"},0xa8997c);break;
      case SideStory::EstatePlate:
        prop_art(x,y,{"╔═══╗","║11 ║","║↓↶ ║","╚═══╝"},0xa09579);break;
      case SideStory::ArchiveCopy:
        prop_art(x,y,{"╭─┬───╮","│11▤▥ │","╰─────╯"},0x8e9da2);break;
      case SideStory::Casting:
        if(!(state_.adventure.task_items[1]&iceberg::side_flag(iceberg::SideFlag::Casting)))
          prop_art(x,y,{"  ╭──╮  ","  │  │  ","  │  │  ","╭─┘  └─╮","╰──┴───╯"},0xd0a199);
        break;
      case SideStory::Intercom:
        prop_art(x,y,{"╔═══╗","║▤ ◦║","║╭╮ ║","╚╪╝═╝"},0x7e9590);break;
      case SideStory::Tape:
        prop_art(x,y,{"╔═══════╗","║◎───◎ ▪║","╟───────╢","║ ▤▤▤▤  ║","╚═══════╝"},0x9caa92);break;
      case SideStory::Roster:
        prop_art(x,y,{"╭───────╮","│ ▤▤▤▤  │","╞═══════╡","│ ▱ ▱ ▱ │","┴───────┴"},0xaa9679);break;
      case SideStory::EmergencyBell:
        prop_art(x,y,{"╭───╮","│ ⌂ │","╰─┬─╯","  │  "},0xa49e89);break;
      case SideStory::HeatworksMug: {
        const auto bits=state_.adventure.task_items[1];
        draw_scenery_pipe({{21,y-.65},{x+1,y-.65},{x+1,y}},0x816955);
        if(!(bits&iceberg::side_flag(iceberg::SideFlag::HeatworksMugTaken)))
          prop_art(x,y-.65,{"╭──╮╮","╰──╯╯"},0xc2a58a);
        break;
      }
      case SideStory::HeatworksMugBench: {
        const auto bits=state_.adventure.task_items[1];
        const bool returned=bits&iceberg::side_flag(iceberg::SideFlag::HeatworksMugReturned);
        prop_art(x,y,returned?std::vector<std::string>{"╭──╮╮ ▤ ","╰──╯╯   ","╞══════╡","│      │"}:
          std::vector<std::string>{"╞══════╡","│      │"},0xc2a58a);
        if(returned) {
          const double rise=std::fmod(state_.adventure.presentation_time,.95);
          world_text(x-1.1+.25*rise,y-3.6-1.8*rise,rise<.5?"·":"∿",0x9ea697);
        }
        break;
      }
      case SideStory::GardensPot: {
        const auto bits=state_.adventure.task_items[1];
        const auto &v=state_.adventure;
        const bool found=bits&iceberg::side_flag(iceberg::SideFlag::GardenSnailFound);
        const bool wet=bits&iceberg::side_flag(iceberg::SideFlag::GardenSnailWatered);
        prop_art(x,y,found?std::vector<std::string>{"╭──╮  ","│░░╲  ","╰───╲ "}:std::vector<std::string>{" ╭──╮ ","╱░░░░╲","╘════╛"},0xba886e);
        if(found) {
          const double progress=wet?1.-v.garden_snail_left/iceberg::GardenSnailWalkTime:0.;
          const double snail=std::lerp(x+2.1,117.7,progress);
          if(wet)
            for(double trail=x+2.;trail<snail-.7;trail+=1.8)world_text(trail,y-.75,"·",0x699d91);
          const bool extended=!wet||v.garden_snail_left==0||std::fmod(v.garden_snail_left,.7)<.54;
          prop_art(snail,y,extended?std::vector<std::string>{"    ╲╱","  ◉▄▅ "}:std::vector<std::string>{"     ╵","  ◉▄▄ "},0xd2b47d);
        }
        break;
      }
      case SideStory::GardenSnailTap: {
        draw_scenery_pipe({{x,47.4},{x,42},{101,42},{101,48.3}},0x5d8278);
        prop_art(x,y,{"╭─┤","│⊗│","╰┬╯"},0x82aaa0);
        if(state_.adventure.garden_snail_left>0.) {
          const double phase=std::fmod(state_.adventure.garden_snail_left,.48)/.48;
          world_text(101,48.3+1.3*phase*phase,phase>.85?"∿":"╵",0x8ac0b4);
        }
        break;
      }
      case SideStory::GardenSnailShelter:
        prop_art(x+.3,y,{"╭╮   ╭──╮","╲╰─╮╱  ╱ "," ╲░│░ ╱  ","  ╲│╱    "},0x7a9d78);break;
      case SideStory::ArchiveLine: {
        const bool live=state_.adventure.task_items[0]&iceberg::curio_bit(iceberg::Curio::BasementCall);
        prop_art(x,y,live?std::vector<std::string>{"╔═11═╗","║╭╮ ●║","╚╪═══╝"," ╰╴"}:
          std::vector<std::string>{"╔═11═╗","║╭╮ ○║","╚╪═══╝"," ╰╴"},live?0xb2a07d:0x748387);
        break;
      }
      case SideStory::CarbonDial: {
        const auto &v=state_.adventure;
        const auto dial=size_t(node.detail);
        const auto value=v.carbon_dials[dial];
        auto reading=iceberg::CarbonDialReadings[dial][value].get(v.language);
        reading=std::string((5-reading.size())/2,' ')+reading;
        reading.resize(5,' ');
        prop_art(x,y-.5,{"╔═════╗","║"+reading+"║","╚══◉══╝"},value?0xb4a180:0x798c94);
        draw_scenery_pipe({{x,35},{x,33.5},{39.75,33.5}},0x5f747c);
        break;
      }
      case SideStory::CarbonReader: {
        const auto &v=state_.adventure;
        const bool printed=v.task_items[1]&iceberg::side_flag(iceberg::SideFlag::ArchiveCarbonPrinted);
        draw_scenery_pipe({{x,33.5},{x,35}},0x5f747c);
        world_art(23,40,{"╔════╗","║  ╱","║╱","║"},0x495e67);
        world_art(38,40,{"╔════╗","  ╲  ║","    ╲║","     ║"},0x495e67);
        prop_art(x,y-.5,{"╔═══════╗",printed?"║ ▬▬▬ ● ║":"║ ▬▬▬ ○ ║",
          printed?"╚══▤════╝":"╚═══════╝"},printed?0xc4a479:0x8c9e9f);
        if(printed&&v.pickup_left>0.)for(int i=0;i<4;++i) {
          const double age=.65-v.pickup_left;
          world_text(x-1.+i*.55,y-3.-3.*age-i*.2,"·",i%2?0xc4a479:0x797d79);
        }
        break;
      }
      case SideStory::NightWeighbridge: {
        using iceberg::Curio;
        const auto &v=state_.adventure;
        const bool recorded=v.task_items[0]&iceberg::curio_bit(Curio::NightPlateRecorded);
        const bool weighing=v.night_plate_time>0.;
        const bool second=v.night_plate_time>=.9||recorded;
        draw_scenery_pipe({{x,45},{x,49.7},{iceberg::NightPlateLeft,49.7},{iceberg::NightPlateLeft,50.9}},0x515a5d);
        prop_art(x,y-3.,{"╔═══════╗",second?"║ ◴   ◷ ║":weighing?"║ ◴   · ║":"║ ○   ○ ║",
          recorded?"╚══▤════╝":"╚═══════╝"},second?0xba8d6d:0x748282);
        world_text(iceberg::NightPlateLeft,y-.12,"▰",0xb09b66);
        world_text(iceberg::NightPlateRight-.52,y-.12,"▰",0xb09b66);
        if(weighing&&second)
          for(int i=0;i<3;++i) {
            const double phase=std::fmod(v.night_plate_time*1.7+i*.26,1.);
            world_text(x+.45+i*.55,y-4.-phase*2.8,"·",phase<.5?0xd1ab7b:0x786552);
          }
        break;
      }
      case SideStory::NightWindow:
        prop_art(x+1,y-6.,{"╔═══╤═══╗","║░░ │  ░║","║░  │ ░░║","╚═══╧═══╝"},0x47535a);break;
      case SideStory::GardenButton:
        if(!(state_.adventure.task_items[0]&iceberg::curio_bit(iceberg::Curio::GardenButton)))
          prop_art(x,y+1.,{" ◌ ", "╰─╯"},0xbd9d6a);
        break;
      case SideStory::EstateBirdhouse: {
        const bool closed=state_.adventure.task_items[0]&iceberg::curio_bit(iceberg::Curio::GardenButtonReturned);
        prop_art(x,y,closed?std::vector<std::string>{" ╱╲ ","╱──╲","│● │","└─┬┘"}:
          std::vector<std::string>{" ╱╲╱","╱── ","│● │","└─┬┘"},0xb6a184);
        break;
      }
      case SideStory::HarborTicket:
        prop_art(x,y,{"╔═══╗","║ ▬ ║","╞═══╡","│ ▱ │"},0x8ca5a7);break;
      case SideStory::CrownPunch:
        prop_art(x,y,{"╭───╮","│ ▤ │","╞═══╡","  │  "},0x9ca9b2);break;
      case SideStory::BasementBreaker: {
        const bool cut=grid_.switch_flags&iceberg::BasementCircuitCut;
        draw_scenery_pipe({{x,y-.5},{x,39},{91,39}},0x657173);
        prop_art(x,y,cut?std::vector<std::string>{"╔═══╗","║ ○ ║","║ ╲ ║","╚═══╝"}:
          std::vector<std::string>{"╔═══╗","║ ● ║","║ ╱ ║","╚═══╝"},cut?0x8a9290:0xd6a76e);
        break;
      }
      case SideStory::RosterDesk: {
        const auto flags=state_.adventure.task_items[1];
        if(flags&iceberg::side_flag(iceberg::SideFlag::RosterPosted))
          prop_art(x,y,{"╭───────╮","│ 11:14 │","│ ≋≋≋≋  │","└───────┘"},0xc7ae83);
        else if(flags&iceberg::side_flag(iceberg::SideFlag::RosterSealed))
          prop_art(x,y,{" ╭─────╮ "," │╲ ◆╱│ "," ╰─────╯ "},0xa67888);
        else
          prop_art(x,y,{"╔══════╗","║ ▤ ▤  ║","╞══════╡","╵      ╵"},0xa09579);
        break;
      }
    }
  }
  void draw_award_entries(bool menu) {
    const auto &v=state_.adventure;
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    const auto entries=iceberg::award_entries(menu?v.achievement_group:iceberg::AwardGroup::All);
    const auto earned=[&](size_t i){return iceberg::has_award(v.awards,iceberg::Achievement(i));};
    const int selected=std::clamp(v.achievement_selection,0,int(entries.size())-1);
    const auto selected_entry=entries[size_t(selected)];
    const auto &selected_award=iceberg::Achievements[selected_entry];
    const int text_width=cols_-4;
    const auto layout=iceberg::award_list_layout(v,selected_entry,menu,cols_,rows_);
    const int top=layout.top,visible=layout.visible;
    const int start=std::clamp(selected-visible/2,0,std::max(0,int(entries.size())-visible));
    const auto total=std::count_if(entries.begin(),entries.end(),earned);
    if(menu) {
      const auto unlocked=std::popcount(v.awards[0])+std::popcount(v.awards[1]);
      center(2,tr("OSIĄGNIĘCIA","ACHIEVEMENTS")+"  "+std::to_string(unlocked)+
        "/"+std::to_string(iceberg::Achievements.size()),Color::Gold);
      frame(top-1,0,cols_-1,rows_-top,d.stone);
    }
    paint_text(top,2,std::to_string(total)+" / "+std::to_string(entries.size())+
      (menu?" · "+iceberg::AwardGroups[size_t(v.achievement_group)].get(v.language):""),d.accent);
    if(menu&&int(entries.size())>visible) {
      const auto position=std::to_string(selected+1)+"/"+std::to_string(entries.size());
      if(cols_>=38)paint_text(top,cols_-2-int(position.size()),position,d.light);
      if(start>0)paint_text(top+1,cols_-2,"↑",d.accent);
      if(start+visible<int(entries.size()))paint_text(top+visible,cols_-2,"↓",d.accent);
    }
    for(int n=start;n<std::min(int(entries.size()),start+visible);++n) {
      const auto i=entries[size_t(n)];
      const auto &award=iceberg::Achievements[i];
      const bool concealed=award.hidden&&!earned(i);
      const auto icon=concealed?"?":award.icon;
      const uint32_t ink=earned(i)?(award.rare?0xffba64u:0xffd68au):d.light;
      auto label=glyphs(std::string(n==selected?"▸ ":"  ")+icon+" "+(earned(i)?"◆ ":"◇ ")+iceberg::award_title(award,earned(i),v.language));
      std::string line;
      for(int x=0;x<std::min(int(label.size()),text_width);++x)
        line+=x==text_width-1&&int(label.size())>text_width?"…":label[size_t(x)];
      if(menu&&n==selected)for(int x=2;x<cols_-3;++x)
        put(top+1+n-start,x,{" ",Color::Decor,false,false,0,d.light,0x20313a});
      if(menu&&n==selected) {
        const auto glyph_line=glyphs(line);
        for(int x=0;x<int(glyph_line.size());++x)
          put(top+1+n-start,x+2,{glyph_line[size_t(x)],Color::Decor,true,false,0,
             ink,0x20313a});
      } else paint_text(top+1+n-start,2,line,ink);
    }
    int y=layout.detail_top;
    for(const auto &line:layout.title)paint_text(y++,2,line,0xffd68a,true);
    if(menu) {
      const auto status=earned(selected_entry)?(selected_award.rare?tr("◆ Zdobyte · rzadkie","◆ Unlocked · rare"):
        tr("◆ Zdobyte","◆ Unlocked")):tr("◇ Zablokowane","◇ Locked");
      paint_text(y++,2,status,earned(selected_entry)?0xffd68a:d.accent);
    }
    for(const auto &line:layout.condition)paint_text(y++,2,line,0xa8bfc2);
    const auto controls=menu?tr("↑↓ PgUp/Dn · B grupy · P wróć","↑↓ PgUp/Dn · B groups · P back"):
      tr("↑↓ PgUp/Dn · B zakładka · TAB","↑↓ PgUp/Dn · B tab · TAB back");
    paint_text(rows_-2,2,controls,d.light);
  }
#include "iceberg_title.hpp"
  void draw_iceberg_menu() {
    auto &v=state_.adventure;
    if(v.save_picker||v.tour_picker){draw_profile_picker();return;}
    if(v.achievement_menu){draw_award_entries(true);return;}
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    title_field();
    title_wordmark();
    const int spacing=rows_>=32?2:1;
    const int first=std::max(7,(rows_-spacing*8)/2+1);
    const int left=cols_*55/100;
    std::array<std::string,8> labels{
      v.can_continue?tr("KONTYNUUJ PODRÓŻ","CONTINUE JOURNEY"):tr("ROZPOCZNIJ PODRÓŻ","BEGIN JOURNEY"),
      tr("NOWA HISTORIA","NEW STORY"),v.endless_resume?tr("WZNÓW WYPRAWĘ BEZ KOŃCA","RESUME ENDLESS EXPEDITION"):tr("WYPRAWA BEZ KOŃCA","ENDLESS EXPEDITION"),
      v.trial_resume?tr("WZNÓW PRÓBĘ MISTRZOWSKĄ","RESUME MASTERY TRIAL"):
        v.trial_replay?tr("POWTÓRZ PRÓBĘ MISTRZOWSKĄ","REPLAY MASTERY TRIAL"):tr("PRÓBA MISTRZOWSKA","MASTERY TRIAL"),
      tr("USTAWIENIA","SETTINGS"),
      tr("TRASY KLASYCZNE","CLASSIC COURSES"),tr("OSIĄGNIĘCIA","ACHIEVEMENTS"),tr("GRA WIELOOSOBOWA","MULTIPLAYER")};
    for(int i=0;i<int(labels.size());++i) {
      bool selected=v.selected==i;
      menu_choice(first+i*spacing,left,cols_-left-2,
        (selected?"▸ ":"  ")+std::to_string(i+1)+"  "+labels[size_t(i)],selected);
    }
    if(v.selected==2||v.selected==3) {
      const int r=rows_-6;
      fill(r,0,cols_,2,Color::Default);
      center(r,tr("J zmień dzielnicę · ","J change district · ")+iceberg::Districts[size_t(v.run_district)].name.get(v.language),Color::Player);
      const auto &record=v.trials[size_t(v.run_district)];
      if(v.selected==3&&record.complete)center(r+1,trial_record_lines(record,cols_).front(),Color::Gold);
      else if(v.selected==2)center(r+1,tr("Najdalsza wyprawa: ","Farthest expedition: ")+std::to_string(v.endless_best),Color::Gold);
    }
    center(rows_-2,tr("↑↓ wybór  ENTER graj  B zagadki  E ucieczka  X bez końca  L język  Q wyjdź","↑↓ choose  ENTER play  B puzzles  E escape  X endless  L language  Q quit"),Color::Text);
    if(v.notice_left>0)center(rows_-3,v.notice,Color::Gold);
    if(v.save_error)center(rows_-1,save_failure_hint(),Color::Hazard);
    if(v.confirm_new) {
      frame(9,5,cols_-10,8,d.accent);
      center(11,restart_title(),Color::Gold);
      center(13,v.selected==1?tr("Zastąpi to zapis obecnej podróży.","This replaces the current journey save."):restart_warning());
      center(15,v.selected==1?tr("ENTER potwierdź   P anuluj","ENTER confirm   P cancel"):
        tr("E zastąp   P anuluj","E replace   P cancel"));
    }
    if(v.settings) {
      frame(8,5,cols_-10,14,d.accent);
      center(10,tr("USTAWIENIA","SETTINGS"),Color::Gold);
      center(12,tr("1  Muzyka: ","1  Music: ")+std::to_string(int(v.music_volume*100))+"%");
      center(13,tr("2  Efekty: ","2  Effects: ")+std::to_string(int(v.effects_volume*100))+"%");
      center(14,tr("3  Otoczenie: ","3  Ambience: ")+std::to_string(int(v.ambience_volume*100))+"%");
      center(15,tr("4  Strój: ","4  Outfit: ")+std::to_string(v.outfit+1));
      center(16,tr("5  Pauza po utracie fokusu ","5  Pause on focus loss ")+
        (v.pause_on_focus_loss?tr("wł.","on"):tr("wył.","off")));
      center(17,tr("6  Zapisy i przegląd zmian","6  Saves and debug tour"));
      center(18,tr("7  Płynna kamera (test) ","7  Smooth camera (experimental) ")+
        (v.smooth_camera?tr("wł.","on"):tr("wył.","off")));
      center(19,tr("L  Język: POLSKI","L  Language: ENGLISH"));
      center(20,tr("ENTER wróć","ENTER return"));
    }
  }
  std::vector<std::string> trial_record_lines(const iceberg::Record &record,int width) const {
    const auto time=tr("Rekordy: ","Records: ")+fixed(record.best_seconds)+"s";
    const auto rest=std::to_string(record.best_deaths)+tr(" powrotów · "," retries · ")+
      std::to_string(record.best_treasures)+" ◆";
    const auto summary=time+" · "+rest;
    if(iceberg::cell_length(summary)<=width)return {summary};
    return {time,rest};
  }
#include "iceberg_route_render.hpp"
  void draw_iceberg_journal() {
    const auto &v=state_.adventure;auto l=v.language;
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    frame(0,0,cols_,rows_,0x637f8e);
    const auto overlay_title=!v.map?tr("KSIĘGA ZADAŃ","QUEST BOOK"):
      v.map_room?tr("PLAN POKOJU","ROOM MAP"):
      v.mode==iceberg::Mode::Endless?tr("OŚ WYPRAWY","EXPEDITION TIMELINE"):
      v.mode==iceberg::Mode::Trial?tr("OŚ PRÓBY","MASTERY TIMELINE"):tr("MAPA PODRÓŻY","JOURNEY MAP");
    paint_text(1,2,overlay_title,d.accent,true);
    if(v.map) {
      if(v.tour_scene<0) {
        const auto action=v.mode!=iceberg::Mode::Campaign?
          (v.map_room?tr("Oś trasy","Timeline"):tr("Plan pokoju","Room map")):
          v.map_room?tr("Dzielnice","District map"):v.map_route?tr("Plan pokoju","Room map"):tr("Trasa","Journey route");
        paint_text(2,2,"[B]",d.accent,true);
        paint_text(2,6,action,d.light);
      }
      if(v.map_room) {
        draw_room_map(3,rows_-7);
        paint_text(rows_-2,2,tr("J/P wróć","J/P return"),d.light);
        return;
      }
      if(v.mode!=iceberg::Mode::Campaign) {
        draw_iceberg_route_map(3,rows_-6);
        paint_text(rows_-3,2,iceberg::browsing_expedition_room(v)?
          tr("ENTER obecny pokój · J/P wróć","ENTER current room · J/P back"):
          tr("J/P wróć","J/P back"),d.light);
        if(!v.route.rooms.empty())
          paint_text(rows_-2,2,v.mode==iceberg::Mode::Endless?tr("↑↓ pokoje · ←→ odcinki","↑↓ rooms · ←→ legs"):
            tr("↑↓ pokoje","↑↓ rooms"),d.light);
        return;
      }
      paint_text(3,2,v.map_route?tr("  Dzielnice  ·  [Trasa]","  Districts  ·  [Route]"):tr("[Dzielnice]  ·   Trasa","[Districts]  ·   Route"),d.light);
      if(v.map_route)draw_iceberg_route_map(5,rows_-9);
      else {
        bool roomy=rows_>=30;int first=5,spacing=roomy?2:1;
        for(int i=5;i>=0;--i) {
          int y=first+(5-i)*spacing;
          std::string marker=i==v.district?"● ":i>v.unlocked?"□ ":"○ ";
          paint_text(y,2,(v.selected==i?"▸ ":"  ")+marker+iceberg::Districts[size_t(i)].name.get(l),v.selected==i?d.accent:i<=v.unlocked?d.light:0x7c8492);
        }
        int y=first+6*spacing+1;
        for(const auto &line:wrap(iceberg::district_travel_status(v,std::clamp(v.selected,0,5),grid_.room_role),cols_-4))if(y<rows_-4)paint_text(y++,2,line,0xeee7d6);
      }
      const auto selection=v.map_route?
        (iceberg::browsing_campaign_leg(v)?tr("↑↓ odc. · ENTER obecny odcinek","↑↓ leg · ENTER current leg"):tr("↑↓ odcinek","↑↓ leg")):
        iceberg::district_travel_available(v,v.selected)?tr("↑↓ wybór · ENTER podróż","↑↓ select · ENTER travel"):
        tr("↑↓ wybór","↑↓ select");
      paint_text(rows_-3,2,selection,d.light);
      paint_text(rows_-2,2,tr("J/P wróć","J/P return"),d.light);
      return;
    }
    const bool narrow=cols_<48;
    const std::array<std::string,4> tabs{tr("Aktywne","Active"),
      narrow?tr("Gotowe","Done"):tr("Ukończone","Completed"),
      narrow?tr("Akta","Notes"):tr("Notatki","Notes"),
      narrow?tr("Cele","Awards"):tr("Osiągnięcia","Achievements")};
    std::string tabline;for(int i=0;i<4;++i){if(i)tabline+=" · ";tabline+=i==v.journal_tab?"["+tabs[size_t(i)]+"]":tabs[size_t(i)];}
    paint_text(3,2,tabline,d.light);
    if(v.journal_tab==3) {draw_award_entries(false);return;}
    auto entries=iceberg::journal_entries(v);
    if(entries.empty()) {
      int y=7;for(const auto &line:wrap(v.journal_tab==1?tr("Ukończone zadania i ich skutki pojawią się tutaj.","Completed tasks and their outcomes will appear here."):tr("Znalezione dokumenty możesz tutaj przeczytać ponownie.","Documents you find can be read again here."),cols_-4))paint_text(y++,2,line,0xeee7d6);
    } else {
      int choice=std::clamp(v.selected,0,int(entries.size())-1),selected=entries[size_t(choice)];
      auto title=[&](int entry){return entry<0?tr("Główna podróż","Main journey"):entry==200?tr("Oryginalny plan sieci","Original network plan"):entry==100?tr("Dziecięcy plan mieszkania","A child's apartment plan"):entry==101?tr("Nagranie z klatki jedenastej","Stairwell eleven recording"):entry==102?tr("Protokół zamknięcia","Closure log"):iceberg::Quests[size_t(entry)].title.get(l);};
      bool wide=cols_>=100&&rows_>=26;int detail_x=wide?cols_/2:2,detail_width=cols_-detail_x-3,y=5;
      if(wide) {
        int visible=rows_-10,start=std::clamp(choice-visible/2,0,std::max(0,int(entries.size())-visible));
        for(int i=start;i<std::min(start+visible,int(entries.size()));++i) {
          auto label=(i==choice?"▸ ":"  ")+title(entries[size_t(i)]);
          auto chars=glyphs(label);if(int(chars.size())>detail_x-4){label.clear();for(int j=0;j<detail_x-5;++j)label+=chars[size_t(j)];label+="…";}
          paint_text(5+i-start,2,label,i==choice?d.accent:0xc8bbb8);
        }
      } else {paint_text(y++,2,std::to_string(choice+1)+" / "+std::to_string(entries.size()),0x9aa9b6);}
      auto paragraph=[&](const std::string &value,uint32_t color){for(const auto &line:wrap(value,detail_width))if(y<rows_-4)paint_text(y++,detail_x,line,color);};
      paragraph(title(selected),d.accent);++y;
      if(selected<0) {
        paragraph(v.quest_focus<0?tr("◆ BIEŻĄCY CEL","◆ CURRENT FOCUS"):tr("PODRÓŻ","JOURNEY"),d.light);
        paragraph(iceberg::journey_next_step(v),0xeee7d6);
      } else if(selected>=100) {
        paragraph(tr("E / ENTER — otwórz zapis","E / ENTER — open record"),0xeee7d6);
        paragraph(selected==200?tr("Plan łączy archiwum z ogrodami. Obejście biegnie pod szklarniami.","The plan connects the archive to the gardens. The bypass runs beneath the greenhouses."):tr("Zapis zachowany po odkryciu na trasie.","A record kept after finding it on the route."),0xc8bbb8);
      } else {
        const auto &quest=iceberg::Quests[size_t(selected)];
        paragraph(std::string(iceberg::Npcs[size_t(quest.owner)].name)+" · "+(v.quests[size_t(selected)]==3?tr("UKOŃCZONE","COMPLETE"):v.quests[size_t(selected)]==2?tr("WRÓĆ DO ZLECENIODAWCY","RETURN TO TASK GIVER"):std::to_string(v.quest_counts[size_t(selected)])+" / "+std::to_string(quest.required)),d.light);
        if(v.quest_focus==selected&&v.quests[size_t(selected)]<3)paragraph(tr("◆ BIEŻĄCY CEL","◆ CURRENT FOCUS"),d.accent);
        paragraph(iceberg::quest_next_step(v,selected),0xeee7d6);
        if(v.quests[size_t(selected)]==3){++y;paragraph(tr("E — listy, podziękowania i nagroda","E — letters, thanks and reward"),d.light);}
      }
    }
    paint_text(rows_-3,2,tr("↑↓ wybór · E cel/czytaj","↑↓ select · E focus/read"),d.light);
    paint_text(rows_-2,2,tr("B zakładka · TAB/P wróć","B tab · TAB/P return"),d.light);
  }
  std::string quest_focus_hint() const {
    const auto &v=state_.adventure;int q=v.quest_focus;
    if(q<0||q>=8||v.quests[size_t(q)]==0||v.quests[size_t(q)]==3)return "";
    return "◆ "+iceberg::Quests[size_t(q)].title.get(v.language)+"  "+std::to_string(v.quest_counts[size_t(q)])+"/"+std::to_string(iceberg::Quests[size_t(q)].required);
  }
  std::string dialogue_fragment(const std::string &line,size_t &remaining) const {
    std::string shown;
    for(const auto &ch:glyphs(line)) {
      if(ch==" "){shown+=' ';continue;}
      if(remaining){shown+=ch;--remaining;}else shown+=' ';
    }
    return shown;
  }
  void draw_dialogue_replies(const iceberg::Dialogue &dialogue,int film_top=-1) {
    const int courier=screen(state_.player.x,state_.player.y).second;
    const auto layout=iceberg::reply_layout(rows_,courier);
    const int top=film_top>=0?film_top:layout.top;
    reply_first_row_=top+3;
    frame(top,1,cols_-2,layout.height,0xe4ad68);
    const bool shop=dialogue.outfitter_item>=0;
    const auto language=state_.adventure.language;
    const int shop_district=dialogue.outfitter_district;
    const auto title=shop?iceberg::Markets[size_t(shop_district)].name.get(language)+" · ◉ "+
      std::to_string(dialogue.outfitter_tokens):tr("TWOJA ODPOWIEDŹ","YOUR REPLY");
    paint_text(top+1,3,title,0xe4ad68,true);
    std::array<std::string,2> choices;
    if(shop) {
      const auto item=iceberg::market_item(shop_district,dialogue.outfitter_item);
      paint_text(top+2,3,item.name.get(language)+" · "+std::to_string(item.price)+" ◉",0xeee7d6);
      paint_text(top+4,5,item.effect.get(language),0x9dd4dd);
      const int shortfall=item.price-dialogue.outfitter_tokens;
      choices[0]=iceberg::owns_market_item(state_.adventure.cosmetics,state_.adventure.task_items[1],
        shop_district,dialogue.outfitter_item)?tr("Kupione","Owned"):
        shortfall>0?tr("Brakuje ","Need ")+std::to_string(shortfall)+" ◉":tr("Kup","Buy");
      choices[1]=dialogue.outfitter_item+1<iceberg::market_stock_size(shop_district)?
        tr("Następny przedmiot","Next item"):tr("Zamknij sklep","Close shop");
    } else for(int i=0;i<2;++i)choices[size_t(i)]=iceberg::civic_reply(dialogue.reply_scene,i).choice.get(language);
    for(int i=0;i<2;++i) {
      int row=reply_first_row_+i*2;
      const bool selected=i==dialogue.reply_option;
      if(selected)for(int x=2;x<cols_-2;++x)
        buffer_[row][x].background=blend_light(iceberg_base_background(),0xe4ad68,.14);
      paint_text(row,3,selected?"▸":" ",0xe4ad68);
      for(const auto &line:wrap(choices[size_t(i)],cols_-8))
        paint_text(row++,5,line,selected?0xe4ad68:0xeee7d6,selected);
    }
    paint_text(top+7,3,state_.paused?tr("E/ENTER wznów","E/ENTER resume"):
      tr("↑↓ wybór · ENTER","↑↓ select · ENTER"),0x9dd4dd);
  }
  void draw_iceberg_dialogue() {
    const auto &dialogue=state_.adventure.dialogue;if(!dialogue.active())return;
    if(dialogue.choosing()){draw_dialogue_replies(dialogue);return;}
    const auto &line=dialogue.lines[dialogue.page];
    const bool courier_speaks=line.speaker==iceberg::CourierSpeaker;
    const auto &npc=iceberg::Npcs[size_t(std::clamp(line.speaker,0,7))];
    int courier=screen(state_.player.x,state_.player.y).second;
    auto layout=iceberg::dialogue_layout(line.text.get(state_.adventure.language),cols_,rows_,courier,dialogue.segment);
    const auto speaker_ink=courier_speaks?courier_cap():npc.color;
    frame(layout.top,layout.left,layout.width,layout.height,blend_light(iceberg_base_background(),speaker_ink,.66));
    for(int x=layout.left+1;x<layout.left+layout.width-1;++x)
      buffer_[layout.top+1][x].background=blend_light(iceberg_base_background(),speaker_ink,.14);
    std::string name=courier_speaks?tr("KURIER","COURIER"):line.speaker<0?tr("DOKUMENT","DOCUMENT"):npc.name;
    if(layout.pages>1)name+="  "+std::to_string(dialogue.segment+1)+"/"+std::to_string(layout.pages);
    paint_text(layout.top+1,3,name,speaker_ink,true);
    if(layout.portrait) {
      if(courier_speaks||(line.speaker>=0&&line.speaker<7)) {
        draw_resident_portrait(layout.top+2,line.speaker,dialogue.revealing);
      } else for(int i=0;i<8;++i) {
        static const char *paper[]={"   ╭────────╮   ","   │ ≋≋≋≋≋  │   ","   │ ≋≋≋≋≋≋ │   ","   │ ≋≋≋≋   │   ","   │        │   ","   │ ≋≋≋≋≋  │   ","   │    ▣   │   ","   ╰────────╯   "};
        std::string portrait=line.speaker<0?paper[i]:npc.portrait[size_t(i)];
        if(grid_.room_role==iceberg::RoomRole::Secret&&line.speaker==7&&dialogue.page>=2&&i==2)portrait="   │ │    │ │   ";
        paint_text(layout.top+2+i,3,portrait,npc.color);
      }
    }
    size_t remaining=dialogue.visible_characters;int first=std::clamp(dialogue.segment,0,layout.pages-1)*layout.text_rows;
    for(int i=first;i<std::min(first+layout.text_rows,int(layout.body.size()));++i)
      paint_text(layout.text_y+i-first,layout.text_x,dialogue_fragment(layout.body[size_t(i)],remaining),0xeee7d6);
    paint_text(layout.top+layout.height-2,layout.text_x,state_.paused&&!state_.journal?tr("E/ENTER wznów","E/ENTER resume"):dialogue.revealing?tr("E/ENTER: tekst od razu","E/ENTER: instant text"):tr("E/ENTER: dalej","E/ENTER: continue"),npc.color);
  }
#include "iceberg_crown_film_render.hpp"
  // Small enamel district signs, in the same palette as their streets.
  void draw_district_sign() {
    static constexpr const char *signs[6][6]={
      {"...a....","..sss...","..lal...","ssssssss",".aaaaaa.","ll..ll.."},
      {"..a..a..",".s..s...",".a..a...",".a..ass.",".sssssss",".slssls."},
      {"..s.....",".sss.ss.","ssssssss","salslsas","ssssssss","salslsls"},
      {"........","sss..sss","laassaal","lllsslll","ssassass","..ssss.."},
      {"....ll..","aa.lsl..",".alsl...",".ssl.aa.","...lls..","..ssss.."},
      {".....a..","..l..ll.",".lll.lsl","lssllsss","sssss.ss","ss.s...."}
    };
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    auto ink=[&](char pixel) {
      return pixel=='s'?d.stone:pixel=='a'?d.accent:pixel=='l'?d.light:iceberg_base_background();
    };
    const auto &icon=signs[grid_.district];
    for(int y=0;y<3;++y)for(int x=0;x<8;++x)
      put(y,2+x,{"▀",Color::Decor,false,false,0,ink(icon[y*2][x]),ink(icon[y*2+1][x])});
  }
  void tint_controls(int y,bool primary) {
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    const auto key=blend_light(iceberg_base_background(),d.stone,primary?.67:.42);
    // Keep the text itself intact for keyboard users and narrow layouts.
    for(int x=2;x<cols_;++x) {
      auto &c=buffer_[y][x];
      if(c.glyph==" ")continue;
      char ch=c.glyph[0];
      if((ch>='A'&&ch<='Z')||ch=='/') {
        c.background=key;c.rgb=primary?0xffedcbu:d.light;
      } else c.rgb=primary?0xe1e7e8:0xa8b9c3;
    }
  }
  std::string circuit_title() const {
    const auto &wave=state_.blackout;
    if(wave.leg)return (wave.sprint?tr("SPRINT ×2 ","SPRINT ×2 "):tr("UCIECZKA ∞ ","ESCAPE ∞ "))+std::to_string(wave.leg);
    return (wave.enabled?tr("UCIECZKA ","ESCAPE "):tr("ZAGADKA ","PUZZLE "))+std::to_string(grid_.district+1)+"/6";
  }
  std::string room_hud_stats(int width=0) const {
    const auto &v=state_.adventure;
    std::string stats;
    auto append=[&](const std::string &field) {
      auto next=stats.empty()?field:stats+"   "+field;
      if(!width||iceberg::cell_length(next)<=width)stats=std::move(next);
    };
    if(!grid_.sweets.empty())
      append(tr("Żetony ","Tokens ")+std::to_string(state_.sweets_count())+"/"+std::to_string(grid_.sweets.size()));
    if(state_.blackout.leg) {
      append("♥ "+std::to_string(state_.blackout.lives));
      append(std::to_string(state_.blackout.score)+tr(" pkt"," pts"));
    } else append(tr("Powroty ","Retries ")+std::to_string(state_.deaths));
    if(v.tour_scene<0) {
      if(v.mode==iceberg::Mode::Endless)append(tr("Głębokość ","Depth ")+std::to_string(v.depth));
      else if(grid_.room_role==iceberg::RoomRole::Traverse)
        append(std::to_string(v.room+1)+"/"+std::to_string(iceberg::RoomsPerLeg));
    }
    if(state_.multiplayer)append("◌ "+std::to_string(state_.ghosts.size()));
    return stats;
  }
#include "iceberg_compact_render.hpp"
  void draw_achievement_toast() {
    const auto &v=state_.adventure;
    if(state_.menu||state_.paused||state_.journal||!iceberg::achievement_toast_visible(v))return;
    const double progress=std::min({(iceberg::AchievementToastTime-v.achievement_left)/.24,
      v.achievement_left/.26,1.});
    constexpr int width=28,height=5;
    const int left=cols_-width-2,bottom=rows_-3;
    const int top=bottom-height+int(std::ceil(height*(1.-progress*progress*(3.-2.*progress))));
    const auto &award=iceberg::Achievements[size_t(v.achievement_toast)];
    const auto &name=award.title.get(v.language);
    const uint32_t rim=award.rare?0xffd17d:0xc4aa73;
    if(award.rare) {
      const double fade=progress*(.8+.2*std::cos((iceberg::AchievementToastTime-v.achievement_left)*7.));
      const auto glow=blend_light(0x18242b,0x845429,fade);
      for(int y=std::max(4,top-1);y<std::min(bottom,top+height+1);++y)
        for(int x=left-1;x<=left+width;++x)
          if(y==top-1||y==top+height||x==left-1||x==left+width)
            put(y,x,{" ",Color::Decor,false,false,0,0,glow});
    }
    for(int y=std::max(4,top);y<std::min(bottom,top+height);++y) {
      const bool border=y==top||y==top+height-1;
      for(int x=left;x<left+width;++x) {
        const char *glyph=border?(x==left||x==left+width-1?"+":"─"):
          (x==left||x==left+width-1?"│":" ");
        put(y,x,{glyph,Color::Decor,false,false,0,rim,0x18242b});
      }
    }
    if(top+1<bottom)paint_text(top+1,left+2,std::string(award.icon)+" "+
      (award.rare?tr("RZADKIE OSIĄGNIĘCIE","RARE ACHIEVEMENT"):tr("OSIĄGNIĘCIE","ACHIEVEMENT")),rim,true);
    if(top+2<bottom) {
      const auto letters=glyphs(name);
      std::string title;
      for(int x=0;x<std::min(width-4,int(letters.size()));++x)
        title+=x==width-5&&int(letters.size())>width-4?"…":letters[size_t(x)];
      paint_text(top+2,left+2,title,0xffe3a5,true);
    }
    if(top+3<bottom)paint_text(top+3,left+2,tr("B · opis","B · details"),0xa5c1c4);
  }
  void draw_iceberg() {
    const auto &dialogue=state_.adventure.dialogue;
    if(dialogue.active()&&dialogue.cinematic&&!state_.menu&&!state_.journal) {
      draw_crown_film();
      return;
    }
    const auto &v=state_.adventure;
    if(state_.menu) {
      if(cols_<76||rows_<24)draw_iceberg_compact();
      else draw_iceberg_menu();
      return;
    }
    draw_iceberg_world();
    draw_room_shutter();
    draw_achievement_toast();
    if(v.death_left>0&&!state_.menu&&!state_.paused&&!state_.journal&&!v.map&&!v.inspecting&&!dialogue.active()) {
      const auto label=tr("ŚMIERĆ · POWRÓT DO LAMPY","DIED · BACK AT CHECKPOINT");
      const int width=iceberg::cell_length(label),left=(cols_-width)/2;
      fill(4,left-1,width+2,1,Color::Default);
      paint_text(4,left,label,0xffa093,true);
    }
    if(cols_<76||rows_<24){draw_iceberg_compact();return;}
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    fill(0,0,cols_,4,Color::Default);
    std::string mode=iceberg::circuit_room(grid_.template_id)?circuit_title():v.tour_scene>=0?tr("PRZEGLĄD ZMIAN ","DEBUG TOUR ")+std::to_string(v.tour_scene+1)+"/"+std::to_string(iceberg::DebugTour.size()):v.revisit?tr("POWRÓT NA TRASĘ","REVISIT"):v.mode==iceberg::Mode::Campaign?tr("PODRÓŻ","JOURNEY"):v.mode==iceberg::Mode::Endless?tr("BEZ KOŃCA","ENDLESS"):tr("PRÓBA","TRIAL");
    const auto stats=mode+"   "+room_hud_stats();
    const int margin=cols_>=90&&std::max(iceberg::cell_length(v.room_name),iceberg::cell_length(stats))<=cols_-14?12:2;
    if(margin==12)draw_district_sign();
    paint_text(0,margin,d.name.get(v.language),d.accent,true);
    paint_text(1,margin,v.room_name,d.light);
    if(cols_>90) {
      auto seed=state_.parcel.job==Dispatch::Job::None?tr("TRASA ","SEED ")+std::to_string(v.seed):
        (state_.parcel.reserve?tr("ZRYW +1","DASH +1"):std::string{});
      paint_text(0,cols_-2-iceberg::cell_length(seed),seed,blend_light(d.stone,d.light,.46));
    }
    paint_text(2,margin,stats,0xb3c3c8);
    for(int x=margin;x<cols_;++x) {
      auto &cell=buffer_[2][x];
      if(cell.glyph[0]>='0'&&cell.glyph[0]<='9')cell.rgb=0xf5dfb1;
    }
    for(int x=0;x<cols_;++x)paint_text(3,x,"─",x>=2&&x<margin-2?d.accent:d.stone);
    fill(rows_-3,0,cols_,3,Color::Default);
    text(rows_-3,2,state_.ssh_basic?tr("A/D bieg S stop SPACJA skok X zryw I/O ↑/↓ E rozmowa","A/D run S stop SPACE jump X dash I/O ↑/↓ E interact"):
      tr("A/D ruch  SPACJA skok  X zryw  E użyj  B obejrzyj","A/D move  SPACE jump  X dash  E use  B inspect"),Color::Player);
    if(state_.multiplayer)text(rows_-2,2,tr("R powrót  J mapa  P pauza  M menu  U dźwięk","R retry  J map  P pause  M menu  U sound"));
    else text(rows_-2,2,tr("R powrót  TAB zadania  J mapa  P pauza  M menu  U dźwięk","R retry  TAB quests  J map  P pause  M menu  U sound"));
    tint_controls(rows_-3,true);tint_controls(rows_-2,false);
    if(v.save_error)text(rows_-1,2,save_failure_hint(),Color::Hazard);
    else if(state_.player.ledge&&state_.player.ledge_climb_left<=0.)
      text(rows_-1,2,ledge_hint(),Color::Gold);
    else if(const auto footing=fragile_footing_hint();!footing.empty())text(rows_-1,2,footing,Color::Gold);
    else text(rows_-1,2,gameplay_hint(),Color::Gold);
    if(state_.debug)text(5,2,"vx "+fixed(state_.player.vx)+" vy "+fixed(state_.player.vy)+" 120 Hz",Color::Gold);
    if(state_.journal||v.map)draw_iceberg_journal();
    else if(state_.paused&&!v.dialogue.active()) {
      frame(8,5,cols_-10,9,d.stone);
      center(10,tr("CHWILA ODDECHU","A MOMENT TO BREATHE"),Color::Gold);
      center(12,tr("ENTER / P wznów   M menu","ENTER / P resume   M menu"));
      if(state_.blackout.leg)center(14,tr("R ponów · −1 życie","R retry · −1 life"),Color::Player);
      else if(state_.blackout.enabled)center(14,tr("R ponów odcinek","R retry this leg"),Color::Player);
      else if(v.tour_scene>=0) {
        center(14,tr("↑ poprzedni pokój   ↓ następny pokój","↑ previous room   ↓ next room"),Color::Player);
        center(15,tr("Przegląd nie zapisuje postępu.","Tour progress is never saved."));
      } else center(14,tr("Postęp zapisuje się przy lampach i wyjściu.","Progress saves at lamps and when you leave."));
    }
    if(state_.won&&!state_.paused&&!state_.journal&&!v.map&&!v.inspecting&&!v.dialogue.active()) {
      fill(rows_-3,0,cols_,2,Color::Default);
      paint_text(rows_-3,2,state_.blackout.leg?tr("ENTER dalej · E sprint za podwójne punkty","ENTER continue · E sprint for double points"):v.branch_at_door?branch_door_hint():
        tr("E / ENTER — przejdź przez drzwi","E / ENTER — go through the door"),d.accent,true);
      if(!state_.blackout.leg)paint_text(rows_-2,2,tr("R — wróć do lampy","R — return to the lamp"),d.light);
    }
    draw_iceberg_dialogue();
    if(v.inspecting)draw_iceberg_inspection();
  }
