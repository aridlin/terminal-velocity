// Shared cell art for exposed ice, shutter counterweights and the morning quay.
  void draw_crown_tow(const CableTow &tow,bool held) {
    const auto [x,y]=tow.handle(state_.elapsed);
    const auto [a,low]=screen(tow.x,tow.y-3.);
    const auto [b,high]=screen(tow.end_x,tow.end_y-3.);
    const auto [grip,hand]=screen(x,y);
    const int dir=a<b?1:-1;
    const int span=std::max(1,std::abs(b-a));
    if(std::max(a,b)+16<0||std::min(a,b)-16>=cols_)return;
    const double u=tow.travel(state_.elapsed);
    const uint32_t metal=0x657584,wire=0xa7b7c1,body=0x41536b;
    const uint32_t amber=0xe3aa5e,lit=0xacf1cf;
    // A projecting arm at each end keeps the rider clear of both pylons.
    const auto &shelf=iceworld::pattern(grid_.template_id).optional.front();
    const double upper=dir>0?shelf.x+1.:shelf.x+shelf.w-1.;
    for(bool lower:{true,false}) {
      const int head=lower?low:high;
      const int hub=lower?a:b;
      const auto [post,base]=screen(lower?tow.x-dir*2.:upper,lower?tow.y+4.9:shelf.y);
      for(int sy=std::max(4,head);sy<base&&sy<rows_-3;++sy) {
        const int d=sy-head;
        structure_cell(post-1,sy,d%4?"│":"╞",metal,body);
        structure_cell(post,sy,d%4?d%2?"╲":"╱":"═",0x748393,0x263953);
        structure_cell(post+1,sy,d%4?"│":"╡",metal,body);
        if(d>0&&d<=5)structure_cell(post+(lower?dir:-dir)*(6-d),sy,
          lower==(dir>0)?"╱":"╲",metal);
      }
      for(int col=std::min(post,hub);col<=std::max(post,hub);++col) {
        structure_cell(col,head-1,"▄",0x9ca8b5);
        structure_cell(col,head,col%3?"═":"╪",metal,body);
      }
      const bool ready=lower?u==0.:u==1.;
      structure_cell(post,head-2,"▪",ready?lit:amber,0x293449);
      structure_cell(hub,head,"◉",amber,body);
    }
    const auto cable_y=[&](int i){return low+int(std::round(double(high-low)*i/span));};
    for(int i=1;i<span;++i) {
      const int sy=cable_y(i);
      const bool slope=sy!=cable_y(i-1);
      const char *part=slope?(dir>0?"╱":"╲"):"─";
      structure_cell(a+dir*i,sy,part,wire);
      structure_cell(a+dir*i,sy-1,part,metal);
    }
    const int carriage=cable_y(std::clamp((grip-a)*dir,0,span));
    const auto light=held?lit:amber;
    if(carriage>=4&&carriage<rows_-3)paint_text(carriage,grip-2,"╞◉╤◉╡",light);
    for(int r=std::max(4,carriage+1);r<hand&&r<rows_-3;++r)paint_text(r,grip,"║",wire);
    if(hand>=4&&hand<rows_-3)paint_text(hand,grip-2,"╰─┴─╯",light,true);
  }

  void draw_crown_cradle(const MovingPlatform &platform,const Rect &deck) {
    const double row=aspect_*scale_,base_center=platform.base.x+platform.base.w*.5;
    const double deck_center=deck.x+deck.w*.5;
    constexpr uint32_t steel=0x72889a,lamp=0xe4ad68;

    if(platform.dx!=0.) {
      const double rail_y=platform.base.y-5*row;
      const double reach=std::abs(platform.dx)+3*scale_;
      for(int side:{-1,1}) {
        const auto [leg,cap]=screen(base_center+side*reach,rail_y);
        for(int sy=cap+1;sy<rows_-3;++sy) {
          structure_cell(leg,sy,(sy-cap)%5==0?"╫":"║",0x576680,0x293950);
          structure_cell(leg+side,sy,(sy-cap)%2?"╲":"╱",0x4e6378);
        }
      }
      draw_scenery_pipe({{base_center-reach,rail_y},{base_center+reach,rail_y}},steel);
      world_art(base_center-reach,rail_y-row,{"▣"},steel);
      world_art(base_center+reach,rail_y-row,{"▣"},steel);
      world_art(deck_center,rail_y,{"◉"},lamp);
      world_art(deck_center,rail_y+row,{"║","║","║","║"},steel);
    } else {
      const double weight_x=platform.base.right()+2*scale_;
      const double top=platform.base.y-std::abs(platform.dy)-4*row;
      const double bottom=platform.base.y+std::abs(platform.dy)+2*row;
      draw_scenery_pipe({{base_center,bottom},{base_center,top},
        {weight_x,top},{weight_x,bottom}},steel);
      world_art(base_center,top,{"◉"},lamp);
      world_art(weight_x,top,{"◉"},lamp);
      // The other end of the cable rises as the deck descends.
      const double weight_y=2*platform.base.y-deck.y;
      world_art(weight_x-scale_,weight_y-row,{"╔═╗","║▓║","╚═╝"},0x9db8c7);
    }
    world_art(deck_center-3*scale_,deck.y+row,{"╲──╥──╱"," ╲─╨─╱"},steel);
  }

  void draw_rime_shelf(const Rect &shelf,double age) {
    const double row=aspect_*scale_;
    const double brace=shelf.x+.48;
    draw_scenery_pipe({{shelf.x-2.4,shelf.y+2.2},{brace,shelf.y+2.2},{brace,shelf.y+row}},0x829da6);
    if(age>=MovingPlatform::CrackTime&&age<MovingPlatform::RestoreTime) {
      const double drop=age-MovingPlatform::CrackTime;
      if(drop<.6)for(int i=0;i<8;++i) {
        const double x=shelf.x+shelf.w*(i+.5)/8.+std::sin(i*4.2)*drop*1.5;
        const double y=shelf.y+(2.+(i%4)*1.1)*drop*drop;
        world_text(x,y,i%3==0?"✧":"·",drop<.27?0xd1e9ed:0x7dabb9);
      }
      return;
    }
    draw_crown_rib(shelf,age);
    world_text(shelf.x+.3,shelf.y-row,age<MovingPlatform::CrackTime?"╍":"❄",0xb4dfe7);
  }

  void draw_crown_rib(const Rect &beam,double age) {
    const double row=aspect_*scale_;
    const int cells=std::max(4,int(beam.w/scale_));
    const double center=beam.x+beam.w*.5;
    constexpr uint32_t frame=0x6c8797,steel=0xa7c1ce,warning=0xffca85;
    constexpr uint32_t caution=0xe5a55e,dark=0x866048;
    const bool cracked=age<MovingPlatform::CrackTime;
    const bool broken=!cracked&&age<MovingPlatform::RestoreTime;
    const double remaining=MovingPlatform::RestoreTime-age;
    // The lower beam braces against the lower walkway. The upper beam
    // hangs from the underside of the token shelf.
    const double bracket_y=beam.y+row;
    if(beam.y>40.)
      draw_scenery_pipe({{beam.x,bracket_y},{beam.x-2.4,bracket_y},
                         {beam.x-2.4,beam.y+4.}},frame);
    else
      draw_scenery_pipe({{beam.x,bracket_y},{beam.x-2.4,bracket_y},
                         {beam.x-2.4,beam.y-2.},{beam.x-3.6,beam.y-2.}},frame);
    // The warning is bolted to the shoe at the root, so it remains
    // readable when the span breaks away. The outline marks an empty shoe.
    const double shoe_x=beam.x-2.4;
    world_art(shoe_x+scale_,bracket_y-row,{broken?"◇":"◈","╧"},
      cracked?warning:broken&&remaining>=.4?dark:caution);
    if(broken) {
      const double fall=age-MovingPlatform::CrackTime;
      if(fall<.65) {
        for(int side:{-1,1}) {
          const double x=center+side*(.8+fall*.65)-scale_;
          world_art(x,beam.y+row+fall*fall*14,
            {side<0?"═╲":"╱═"},fall<.18?warning:frame);
        }
        if(fall<.32)world_art(center-scale_,beam.y+row*(1.+2.*fall),
          {fall<.14?"·✦·":" · "},warning);
      }
      if(remaining<.4) {
        const double rise=remaining/.4;
        world_art(shoe_x,bracket_y+(1.+rise)*row,{"╎"},steel);
        world_art(beam.x,bracket_y+rise*row,{"╵"},caution);
      }
      return;
    }
    std::string lip="╞",web="╩";
    for(int i=1;i<cells-1;++i) {
      const bool split=cracked&&i==cells/2;
      lip+=split?"╳":"═";
      web+=split&&age>.23?"╲":i%2==0?"╳":"─";
    }
    world_text(beam.x,beam.y,lip+"╡",cracked?warning:steel);
    world_art(beam.x,beam.y+row,{web+"╝"},frame);
    if(cracked)world_art(center-scale_,beam.y-row,{age>.27?"╲✦╱":"╲╷╱"},warning);
  }

  void draw_crown_service_lift(const MovingPlatform &lift,const Rect &deck) {
    constexpr uint32_t frame=0x587185,cable=0x809bab,steel=0xa6bdc9,amber=0xe4ad68;
    const double row=aspect_*scale_,center=deck.x+deck.w*.5,weight_x=deck.right()+3*scale_;
    const double upper=lift.base.y-std::abs(lift.dy),lower=lift.base.y+std::abs(lift.dy);
    const double head=upper-4*row,foot=lower+1.5*row;
    const double left=lift.base.x-2*scale_,right=weight_x+2*scale_;

    draw_scenery_pipe({{left,foot},{left,head},{right,head},{right,foot}},frame);
    world_art(left-2*scale_,foot,{"╞═╧═══════════════╧══╡"," ▓▓                ▓▓ "},frame);
    // The outside rail is braced back to the masonry ledge.
    for(int brace=0;brace<7;++brace)
      world_art(right-(2*brace+1)*scale_,foot+(brace+1)*row,{"╱"},frame);
    for(double y=head+3*row;y<foot-2*row;y+=4*row) {
      world_art(left,y,{"╟─","║╲"},frame);
      world_art(right-scale_,y,{"─╢","╱║"},frame);
    }
    const double weight_y=2*lift.base.y-deck.y;
    draw_scenery_pipe({{center,deck.y},{center,head},{weight_x,head},{weight_x,weight_y}},cable);
    world_art(center-2*scale_,head-row,{"╭───╮","│ ◉ │","╰─┬─╯"},steel);
    world_art(weight_x-scale_,head,{"◉"},steel);
    world_art(weight_x-scale_,weight_y,{"┌─┐","│▓│","└─┘"},cable);
    world_art(center-3*scale_,deck.y+row,{"╲──┬──╱"," ╰─┴─╯"},steel);

    const double change=lift.at(state_.elapsed+.08).y-lift.at(state_.elapsed-.08).y;
    const auto signal=std::abs(change)<.14?"●":change<0?"↑":"↓";
    world_art(left-5*scale_,lower-3*row,{"┌─┐","│ │","└┬┘"," ╞═══╡"},steel);
    world_art(left-4*scale_,lower-2*row,{signal},amber);
    world_art(right,upper-3*row,{"╟──┌─┐","║  │ │","╟──└─┘"},steel);
    world_art(right+4*scale_,upper-2*row,{signal},amber);
  }

  void draw_crown_seam(const Rect &seam,double time) {
    const double row=aspect_*scale_;
    const double center=seam.x+seam.w*.5;
    world_art(seam.x,seam.y-row,{"╶─────╴"},0xa1bdcc);
    for(double y=seam.top()+row;y<seam.bottom();y+=2*row) {
      world_art(seam.left(),y,{"╟"},0x829fb4);
      world_art(seam.right()-scale_,y,{"╢"},0x829fb4);
    }
    // A narrow band of light and drifting ice show the channel's continuity.
    for(int i=0;i<9;++i) {
      const double y=seam.top()+std::fmod(i*2.7+time*2.1,seam.h);
      world_art(center+(i%3-1)*scale_,y,{i%3==1?"│":"·"},i%3==1?0x6e93af:0x577287);
    }
    world_art(seam.left(),seam.bottom(),{"◉","╨"},0xc4deeb);
    world_art(seam.right()-scale_,seam.bottom(),{"◉","╨"},0xc4deeb);
  }

  void draw_crown_landmarks() {
    const auto &d=iceberg::Districts[5];double clock=state_.adventure.presentation_time;
    auto mast=[&](double x,double y) {world_art(x,y,{
      "       ╱╲","      ╱  ╲","     ╱ ╳  ╲","    ╱──┬───╲","       ║","      ╱║╲","     ╱ ║ ╲","    ╱──╫──╲","   ╱   ║   ╲","  ╱────╨────╲"},d.shadow);};
    if(grid_.room_role==iceberg::RoomRole::Settlement) {
      mast(35,31);mast(92,26);
      const double sill=51-7*aspect_*scale_;
      back_facade(4,51,24,6,0x1a283c);
      world_art(4,sill,{" ╱─────────────────────╲","╱_______________________╲","│ ╭─────╮   ╭────────╮ │","│ │  ░  │   │  ░  ░  │ │","│ ╰─────╯   ╰────────╯ │","│     ╭──────╮         │","╰─────┤      ├─────────╯"},d.stone);
      for(int col:{5,15,18})world_art(4+col*scale_,sill+3*aspect_*scale_,{"▥"},0xf0b875);
      world_art(116,38,{"╭─────────────────────╮",tr("│  GÓRNA ŚLUZA  →     │","│  UPPER AIRLOCK →    │"),"╰──────────┬──────────╯","           ║"},d.light);
    } else {
      for(size_t i=0;i<grid_.route_points.size();++i) {
        auto [x,y]=grid_.route_points[i];
        if(i%3==0)mast(x-4,y+2);
        if(i%3==1)world_art(x-3,y+2,{"╲           ╱"," ╲         ╱","  ╲───╳───╱","   ╲     ╱","    ╲   ╱","     ╲ ╱"},d.shadow);
        if(i%4==2&&grid_.masonry_at(int(x),int(y))&&grid_.tows.empty()) {
          const double row=aspect_*scale_;
          world_art(x-3.,y-6*row,{"╭─────╮","│ ▥▥▥ │","╰──┬──╯","   ║","   ║","  ═╩═"},0x6a839c);
        }
      }
      if(grid_.template_id==83) {
        world_art(160,10,{"                 ╱╲","              ╱──┴─╲","           ╱──────────╲","        ╭──┬──┬──┬──┬──╮","        │  │  │  │  │  │","        │  │  │  │  │  │","        ╰──┴──┴──┴──┴──╯","         ╲     ║     ╱","          ╲    ║    ╱","           ╲   ║   ╱"},d.stone);
        // Shutters withdraw continuously after their own crank is operated.
        for(int bit=0;bit<3;++bit) {
          bool open=grid_.switch_flags&(uint64_t(1)<<bit);
          double amount=open?1.:0.;
          if(open&&(state_.adventure.machinery_changed&(uint64_t(1)<<bit)))amount=1-state_.adventure.machinery_left/state_.adventure.machinery_duration;
          int slide=int(std::clamp(amount,0.,1.)*5);
          if(amount<.99)world_art(161+bit*2.8,11-slide*aspect_*scale_,{"╔════╗","║▒▒▒▒║","║▒▒▒▒║","╚════╝"},open?d.accent:d.shadow);
        }
        if((grid_.switch_flags&7)==7) {
          double fade=state_.adventure.machinery_left>0?1-state_.adventure.machinery_left/state_.adventure.machinery_duration:1;
          world_text(163,14,"░▒▓◉▓▒░",fade>.45?d.light:d.accent);
          world_text(145,13,"╶─────────────────────────────",d.stone);
          world_text(169,13,"─────────────────────────────╴",d.stone);
          world_text(148,15,"╲   ·   ·   ·   ·   ·",d.shadow);
          world_text(169,15,"·   ·   ·   ·   ·   ╱",d.shadow);
        }
      }
    }
    for(const auto &platform:grid_.platforms) {
      if(platform.fragile)continue;
      const auto deck=platform.at(state_.elapsed);
      if(platform.service_lift)draw_crown_service_lift(platform,deck);
      else draw_crown_cradle(platform,deck);
    }
    draw_crown_wind();
    for(const auto &ice:grid_.ice_strips) {
      int index=0;
      for(double x=ice.x;x<ice.right();x+=scale_,++index) {
        const bool sheen=(index+int(state_.elapsed*5.))%7==0;
        world_text(x,ice.y-.24,sheen?"━":"╌",sheen?0xd5eff3:0x8db5c1);
      }
    }
    if(grid_.crown_seam)draw_crown_seam(*grid_.crown_seam,clock);
    if(grid_.windbreak_roof) {
      const auto &roof=*grid_.windbreak_roof;
      for(double x=roof.left();x+scale_<roof.right();x+=scale_)
        world_text(x,roof.top(),"━",0xa5bdcf);
      for(double x=roof.left()+2.;x+6*scale_<roof.right();x+=7.)
        world_art(x,roof.bottom(),{"┬────┬"," ╲──╱ "},0x7890a3);
    }
    for(int i=0;i<9;++i) {
      double x=std::fmod(i*29.7+clock*(7+i%3),double(grid_.width()));
      double y=8+i*7+std::sin(clock+i)*.8;
      const Rect flake{x,y,2*scale_,aspect_*scale_};
      if(std::none_of(grid_.air_fields.begin(),grid_.air_fields.end(),[&](const auto &field){return field.area.intersects(flake);}))
        world_art(x,y,{i%3?"╶─":"⠂"},d.shadow);
    }
  }

  void draw_ridge_mast(const AirField &wind) {
    const double row=aspect_*scale_;
    constexpr uint32_t steel=0x8099ae;
    draw_scenery_pipe({{70.5,48},{70.5,36},{73,36},{73,37}},steel);
    for(const auto &step:iceworld::RidgeMastSteps) {
      std::string rail;
      for(int cell=0;cell<int(step.w/scale_);++cell)rail+=cell%3==0?"╤":"─";
      world_text(step.x,step.y-row,rail,steel);
      world_art(step.x+scale_,step.y+row,{" ╲──╱","  ╲╱"},steel);
    }
    prop_art(71.,48.,{"┌─┐","│↑│","└┬┘"," │ "},0xb5d4de);
    const auto x=iceworld::RidgeLaunchX,y=iceworld::RidgeLaunchFloor;
    const bool ready=iceworld::ridge_launch_ready(wind,state_.elapsed);
    const double signal_x=x+2.;
    draw_scenery_pipe({{signal_x,y},{signal_x,y-2.8}},steel);
    // Mount the light above the token so it can be read before collecting it.
    prop_art(signal_x,y-2.6,{"┌───┐",ready?"│ ↗ │":"│ ○ │","└─┬─┘"},
      ready?iceworld::RidgeLaunchReady:iceworld::RidgeLaunchWaiting);
    world_text(x,y-row*.3,"╧",0xb5d4de);
  }

  void draw_ridge_sensors(double amount,bool right) {
    const double row=aspect_*scale_;
    for(const auto &pad:iceworld::pattern(grid_.template_id).optional) {
      const double x=pad.x+pad.w-6*scale_,y=pad.y-5*row;
      world_art(x,y,{"  ╥  ","┌─╨─┐","│   │","└─┬─┘","  ║  "},0x8298ac);
      world_text(x+2*scale_,pad.y,"╨",0x8298ac);
      if(amount<.2)world_text(x+scale_,y+2*row,"·○·",0xa2b9c4);
      else world_text(x+scale_,y+2*row,right?"─▶·":"·◀─",right?0xf4d985:0xabdaee);
      if(amount>=.2) {
        const double tip=x+(right?3.5:.5)*scale_;
        world_text(tip,y-row,amount>.65?(right?"╶╴":"╴╶"):"·",0xb3c4d2);
      }
    }
  }

  void draw_crown_wind() {
    const double elapsed=state_.elapsed,row=aspect_*scale_;
    for(const auto &field:grid_.air_fields) {
      if(field.ax==0)continue;
      const bool active=field.active(grid_.switch_flags);
      const double force=active?field.strength(elapsed):0.;
      const double amount=std::abs(force);
      const bool right=field.ax*force>0;
      if(!field.reverses)for(double edge:{field.area.left(),field.area.right()}) {
        double best=20.;
        std::pair<double,double> landing{};
        for(auto [x,floor]:grid_.route_points) {
          const double distance=std::abs(x-edge);
          if(distance>=best||!grid_.solid_at(int(std::floor(x)),int(std::floor(floor))))continue;
          best=distance;landing={x,floor};
        }
        if(!grid_.windbreak_roof&&best>=20.)continue;
        const auto [x,floor]=grid_.windbreak_roof?
          std::pair{edge,grid_.windbreak_roof->top()}:landing;
        const double y=floor-4*row;
        world_art(x,y,{"╥","║","║","║"},0x8395a9);
        world_text(x,floor,"╨",0x8395a9);
        if(amount<.2)world_art(x+scale_,y,{"╲"," ░"," ╵"},0xb6c5d3);
        else if(right)world_art(x+scale_,y,{amount>.65?"█▓▒░╴":"▓▒░╲"},0xd7ecfa);
        else world_art(x-(amount>.65?5:4)*scale_,y,{amount>.65?"╶░▒▓█":"╱░▒▓"},0xd7ecfa);
      }
      const double width=field.area.w-3*scale_;
      const int count=active&&amount>=.1&&width>0
        ?std::clamp(int(field.area.w*.65),12,60):0;
      const double direction=field.ax>0?1.:-1.;
      // Integrate the gust cycle so snow always travels in the displayed direction.
      const double angular=6.283185307179586/std::max(.01,field.period);
      const double drift=field.period>0
        ?(4/angular)*(std::cos(field.phase*6.283185307179586)-std::cos(elapsed*angular+field.phase*6.283185307179586))
        :0.;
      const double distance=field.reverses?2*drift:field.period>0?8*elapsed+drift:12*elapsed;
      for(int i=0;i<count;++i) {
        double offset=std::fmod(i*6.29+direction*distance,width);
        if(offset<0)offset+=width;
        const double y=field.area.y+std::fmod(i*4.17,field.area.h);
        world_art(field.area.x+offset,y,{amount>.55?(right?"╶─›":"‹─╴"):(right?"·╴":"╶·")},
          amount>.55?0x93bbd6:0x526779);
      }
      if(field.reverses) {
        draw_ridge_sensors(amount,right);
        if(iceworld::has_ridge_mast(grid_))draw_ridge_mast(field);
      }
    }
  }
  void draw_epilogue_landmarks() {
    // The morning round returns to the same post office, one level down.
    draw_post_office();
    const double row=aspect_*scale_;
    const double floor=49.+.125*row;
    const auto &d=iceberg::Districts[0];
    back_facade(53,49,49,10,0x243b46);
    back_facade(104,49,28,8,0x2a414b);
    world_art(104,floor-8*row,{"╭──────────────────────────╮",
      tr("│ CZYTELNIA · DRZWI OTWARTE│","│ READING ROOM · OPEN      │"),
      "├──────────────────────────┤","│ ▤▤▤▤   ▤▤▤▤   ▤▤▤▤       │",
      "│                          │","│   ╭────╮      ╭────╮     │",
      "│   │    │      │    │     │","╰───┴────┴──────┴────┴─────╯"},0x9eb7b2);
    for(int bay=0;bay<3;++bay) {
      const auto [left,foot]=screen(54+bay*6.,floor);
      for(int y=1;y<=8;++y)for(int x=0;x<12;++x) {
        const bool mullion=x==0||x==6||x==11||y==5;
        const bool shade=(x+bay*3+y)%7<2;
        structure_cell(left+x,foot-y,mullion?(y==5?"─":"│"):shade?"╱":" ",
          mullion?0x405561:0x9f8460,mullion?0x182b39:y>5?0xb28b5e:0x795b42);
      }
    }
    // Benches, enamel streetlights and planters are seated on the pavement.
    for(int pos:{23,78,144,167,186}) {
      auto [x,base]=screen(pos,floor);
      for(int y=1;y<10;++y)structure_cell(x,base-y,y==1?"╨":"║",0x6a878e,0x243d48);
      for(int i=0;i<6;++i)structure_cell(x+i,base-10,i?"─":"╭",0x78949a);
      for(int i=3;i<7;++i)structure_cell(x+i,base-9,"▀",0xf4ca86,0x765540);
      for(int i=2;i<=13;++i) {
        structure_cell(x+i,base-3,"▄",0xac7651);
        structure_cell(x+i,base-2,"▀",0xc5905b);
        if(i==3||i==12)structure_cell(x+i,base-1,"╨",0x738a8d);
      }
    }
    world_art(119,floor-8*row,{"╭──────────────╮",tr("│ SPIS · WGLĄD │","│ REGISTER     │"),
      "│ ▤▤▤▤▤▤▤▤▤▤▤  │","╰─────┬──┬─────╯","      │  │","      │  │","      │  │","      ╧  ╧"},
      (grid_.switch_flags&2)?d.light:0x8ca1a7);
  }
  void draw_seed_bed(double center,double floor,bool planted) {
    auto [x,foot]=screen(center,floor+.125*aspect_*scale_);
    for(int i=-7;i<=7;++i) {
      structure_cell(x+i,foot-1,"▄",0x714937,0x966147);
      structure_cell(x+i,foot-2,"▀",0xe5ac65,0x644934);
    }
    if(!planted) {
      prop_art(center,floor-2*aspect_*scale_,{"╭─╮","│⠿│","╰─╯"},0xe4ad68);
      return;
    }
    for(int i=-6;i<=6;i+=3) {
      const int height=i%2?4:3;
      for(int k=3;k<=height;++k)structure_cell(x+i,foot-k,"│",0x87be83);
      structure_cell(x+i-1,foot-height,"◥",0x71a47a);
      structure_cell(x+i+1,foot-height,"◤",0xabce89);
      structure_cell(x+i,foot-height-1,"✦",i%2?0xf9bd7a:0xf4dba3);
    }
  }
