// RenderGrid members. Reactions are cosmetic, bounded and deterministic.
  void draw_contact_shadow() {
    // Tint only the material below the bright lip, never the jump edge.
    const auto &p=state_.player;
    if(p.vy<0||p.ledge||p.vine>=0||p.support>=0)return;
    const auto [cx,feet]=screen(p.x+kPlayerWidth*.5,p.rect().bottom());
    if(cx<0||cx>=cols_||feet<4||feet>=rows_-4)return;
    for(int y=feet;y<std::min(feet+7,rows_-4);++y) {
      auto &lip=buffer_[y][cx];
      if(lip.color==Color::Hazard||lip.color==Color::Solid)return;
      if(lip.color!=Color::Player||!lip.braille_mask)continue;
      for(int i=-2;i<=2;++i) {
        if(cx+i<0||cx+i>=cols_)continue;
        auto &cell=buffer_[y+1][cx+i];
        if(cell.color!=Color::Solid||buffer_[y][cx+i].color!=Color::Player)continue;
        const double strength=(.53-.15*std::abs(i))*(1.-(y-feet)/7.);
        if(cell.rgb)cell.rgb=blend_light(cell.rgb,0x080f1c,strength);
        if(cell.background)cell.background=blend_light(cell.background,0x080f1c,strength);
      }
      break;
    }
  }
  void draw_landing_dust() {
    const auto &dust=state_.dust;
    if(dust.life<=0)return;
    const double age=1.-dust.life/.24;
    // Two small fans leave the feet. Draw under all interactive objects.
    for(int side:{-1,1})for(int i=0;i<2+int(dust.strength*3);++i) {
      double reach=.6+age*(1.6+2.2*dust.strength)*(1.-.14*i);
      double height=.35+4*age*(1-age)*(.25+.32*i)*(.5+dust.strength);
      auto [x,y]=screen(dust.x+side*reach,dust.y-height);
      if(x<0||x>=cols_||y<4||y>=4+play_rows_)continue;
      auto &cell=buffer_[y][x];
      if(cell.color!=Color::Default&&cell.color!=Color::Decor)continue;
      cell.glyph=age>.65?"⠂":side<0?"⠔":"⠢";
      cell.rgb=blend_light(cell.background,0xbce7ed,(1-age)*(.55+.45*dust.strength));
    }
  }
  void draw_water_splash() {
    const auto &v=state_.adventure;
    if(v.water_splash_left<=0)return;
    constexpr uint32_t foam=0xc6edf2;
    const double age=1-v.water_splash_left/iceberg::View::water_splash_duration;
    const double row=aspect_*scale_;
    const auto [center,surface]=screen(v.water_splash_x,v.water_splash_y+.5*row);
    const int spread=2+int(5*age);
    if(surface>=4&&surface<rows_-3) {
      for(int col:{center-spread,center+spread}) {
        if(col<0||col>=cols_)continue;
        const auto &cell=buffer_[surface][col];
        if(cell.background==water_surface_background&&cell.rgb==0x8ed9e5)
          put(surface,col,{age<.65?"≈":"·",Color::Decor,false,false,0,foam});
      }
    }
    if(age<.8)for(int side:{-1,1})
      world_art(v.water_splash_x+side*(.8+age*1.65),
        v.water_splash_y-row*(1.2+5*age*(1-age)),{age<.55?"╵":"·"},foam);
  }
  void draw_dock_tram(double x,double y) {
    world_art(x,y,{"    ╭────────────────────────╮","    │ ▯▯  ▯▯  ▯▯  ▯▯  ▯▯     │","    ├────────────────────────┤","    │   T R A M W A J   02   │","    ╰───◉───────────────◉────╯"},iceberg::Districts[0].accent);
  }
  void draw_machinery_reaction() {
    const auto &v=state_.adventure;if(v.machinery_left<=0)return;
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    double time=v.machinery_duration-v.machinery_left;
    double x=v.machinery_x,y=v.machinery_y;
    if(v.machinery_kind==2||v.machinery_kind==4) {
      // The restored crownward tram crosses the overhead rail, shedding frost
      // behind its wheels. The route remains visible beneath its silhouette.
      double rail=v.machinery_kind==4?40+4*aspect_*scale_:y-10,car=x-29+time*time*15;
      std::string track;for(int i=0;i<int(100/scale_);++i)track+="═";
      world_text(x-35,rail+aspect_*scale_,track,d.stone);
      if(v.machinery_kind==4)draw_dock_tram(car,40);
      else world_art(car,rail-3*aspect_*scale_,{"      ╱╲                ","╭─────┴┴────────────────╮","│ ▯ ▯ ▯ ▯  ║  ▯ ▯ ▯ ▯   │","╰──◉───────╨───────◉───╯"},d.light);
      for(int i=0;i<34;++i) {
        double born=.12+i*.055,age=time-born;
        if(age<0||age>1.15)continue;
        double origin=x-29+born*born*15+3+(i%7)*1.1;
        world_text(origin+(i%3-1)*age*1.8,rail+aspect_*scale_+age*age*5.2,i%4?"·":"⠂",i%3?0x938c96:0xc5bec6);
      }
      if(time<1.6)world_text(car+7*scale_,rail-4*aspect_*scale_,int(time*22)%2?"╲✦╱":" ·✧ ",0xf7d693);
    } else if(v.machinery_kind==5) {
      world_text(x-1,y-1.7,int(time*10)%2?"─◉─":"╲│╱",d.light);
      for(int i=0;i<18;++i){double age=time-i*.055;if(age<0||age>.8)continue;
        world_text(x+(i%5-2)*age*2.4,y-2-age*4+age*age*7,i%4?"⠂":"╴",i%4?0x88bec6:d.accent);}
      for(const auto &bridge:grid_.growth)if(bridge.flag&v.machinery_changed){double tip=bridge.area.x+std::floor(bridge.area.w*bridge.amount);
        world_text(tip,bridge.area.y+2+time*2,int(time*8)%2?"╲":"╱",d.accent);}
    } else {
      int phase=int(time*14)%4;
      const char *wheel[]={"╲│╱","─◉─","╱│╲","╶⊕╴"};
      world_text(x-1,y-1.7,wheel[phase],0xe8d9ac);
      // A pipe wakes up along the local ceiling; no unexplained camera shake.
      for(int i=0;i<12;++i) {
        double age=time-i*.035;if(age<0||age>.8)continue;
        world_text(x-5+i*.9,y-6+age*age*5,i%3?"·":"⠄",0x8d9098);
      }
      if(v.machinery_kind==3)for(int i=0;i<6;++i) {
        double age=time-i*.08;if(age<0)continue;
        world_text(x-6+i*2+std::sin(age*8+i)*.7,y-7+age*age*5,int(age*8+i)%2?"▱":"╱",0xb9c9d1);
      }
      if(v.machinery_kind==1&&time<.55)for(int i=0;i<7;++i) {
        double angle=i*1.15+time*2;
        world_text(x+std::cos(angle)*time*7,y-2+std::sin(angle)*time*4+time*time*3,i%2?"╴":"·",0xf7ce85);
      }
    }
  }
  static constexpr uint32_t vent_idle=0x987b6c,vent_warning=0xf1c66f,vent_active=0xeb6a74;

  void draw_pulse_vent(const PulseHazard &vent) {
    const auto &area=vent.area;
    const auto [left,top]=screen(area.x,area.y);
    const auto [right,bottom]=screen(area.right()-.001,area.bottom()-.001);
    if(right<0||left>=cols_||bottom<4||top>=rows_-3)return;

    const double time=state_.elapsed;
    const bool active=vent.active(time),warning=vent.warning(time);
    const int middle=left+(right-left)/2;
    const int steam_rows=bottom-top;
    const double pressure=(vent.cycle(time)-PulseHazard::warning_start)/(1-PulseHazard::warning_start);
    const int pressure_rows=warning?std::min(steam_rows,1+int(pressure*steam_rows)):0;
    const int ripple=int(time*14);
    const bool warning_above_nozzle=warning&&bottom>=rows_-3;
    for(int y=std::max(4,top);y<std::min(bottom,rows_-3);++y) {
      const bool above_pressure=y<bottom-pressure_rows;
      if(!active&&above_pressure&&!warning_above_nozzle)continue;
      for(int x=std::max(0,left);x<=std::min(right,cols_-1);++x) {
        const bool core=x==middle;
        if(active) {
          const char *steam=core?((y+ripple)%2?"∿":"│"):x==left?"▐":x==right?"▌":"░";
          put(y,x,{steam,Color::Text,false,false,0,core?0xffb7a4:vent_active});
        } else if(above_pressure) {
          if(x==left||x==right)put(y,x,{"┊",Color::Text,false,false,0,0xc39b58});
        } else if(core||x==left||x==right) {
          const char *steam=core?"↑":y==bottom-pressure_rows?"▴":"┊";
          put(y,x,{steam,Color::Text,false,false,0,vent_warning});
        }
      }
    }
    if(bottom<rows_-3) {
      for(int x=std::max(0,left);x<=std::min(right,cols_-1);++x) {
        const char *grate=x==middle?"╧":x==left?"╞":x==right?"╡":"═";
        put(bottom,x,{grate,Color::Text,false,false,0,active?vent_active:warning?vent_warning:vent_idle});
      }
    }
  }

  void draw_room_shutter() {
    const auto &v=state_.adventure;
    if(v.door_left<=0||state_.menu||state_.paused||v.inspecting||v.dialogue.active())return;
    double progress=1-std::clamp(v.door_left/.42,0.,1.);
    double eased=progress*progress*(3-2*progress);
    int covered=int(cols_*.5*(1-eased));
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    for(int y=4;y<rows_-3;++y)for(int x=0;x<covered;++x)for(int side=0;side<2;++side) {
      int col=side?cols_-1-x:x;Cell cell;
      cell.glyph=x==covered-1?(side?"╠":"╣"):y%3==0?"─":" ";
      cell.rgb=d.stone;cell.background=0x11151c;put(y,col,std::move(cell));
    }
  }
