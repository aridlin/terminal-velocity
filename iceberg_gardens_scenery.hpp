// RenderGrid members. Glass, irrigation and rootwork share the world camera.
  void draw_swing_vine(const SwingVine &vine,bool held) {
    const auto [x,y]=vine.tip(state_.vine_time());
    const auto [pivot,top]=screen(vine.x,vine.y);
    const auto [tip,bottom]=screen(x,y);
    const auto &beds=iceworld::pattern(grid_.template_id).optional;
    const bool circuit=iceberg::circuit_room(grid_.template_id);
    const auto [left,floor_a]=circuit?screen(13.,48.):screen(beds[0].x+beds[0].w-1.,beds[0].y);
    const auto [right,floor_b]=circuit?screen(33.,44.):screen(beds[1].x+1.,beds[1].y);
    // The trellis bridges the same two beds as the vine's swing.
    for(int col:{left,right}) {
      const int floor=col==left?floor_a:floor_b;
      for(int r=std::max(4,top-1);r<floor&&r<rows_-3;++r) {
        const int d=r-top;
        structure_cell(col,r,r==floor-1?"╨":d%4?"║":"╫",0x507764,0x1d3b31);
        if(d>0&&d<=3)structure_cell(col+(4-d)*(col==left?1:-1),r,col==left?"╱":"╲",0x507764);
        if(d>3&&d%3==1)structure_cell(col+(d%2?1:-1),r,d%2?"◒":"◓",0x739055);
      }
    }
    for(int col=left-2;col<=right+2;++col) {
      const int i=col-left+2;
      structure_cell(col,top-1,i%5?"═":"╪",0x628561,0x2d523b);
      if(i%3!=0)structure_cell(col,top-2,i%2?"◒":"◓",i%4?0x628c48:0x96a953);
      if(i%7==3)structure_cell(col,top-3,"✿",i%2?0xe29276:0xefcd75);
    }
    world_text(vine.x,vine.y,"●",0xd3e49c);
    const int steps=std::max({1,std::abs(tip-pivot),bottom-top});
    int last_x=pivot,last_y=top;
    for(int i=1;i<steps;++i) {
      const double u=double(i)/steps;
      const int px=pivot+int(std::round((tip-pivot)*u)),py=top+int(std::round((bottom-top)*u));
      const char *part=py==last_y?"─":px==last_x?"│":px>last_x?"╲":"╱";
      if(py>=4&&py<rows_-3)paint_text(py,px,part,0x93bf70);
      if(i%4==0)structure_cell(px+(i%8?1:-1),py,i%8?"◒":"◓",0x719b62);
      last_x=px;last_y=py;
    }
    if(held)world_text(x-1.5*scale_,y-1.5*aspect_*scale_,"◆",0xf0e397);
    else world_text(x,y,"○",0xbee984);
  }


  void draw_flytrap(const PulseHazard &trap) {
    const double now=state_.elapsed,row=aspect_*scale_;
    const double x=trap.area.x+trap.area.w*.5,y=trap.area.bottom();
    const bool active=trap.active(now),warning=trap.warning(now);
    const auto jaw=active?0xf78088:warning?0xebc676:0x9ed082;
    world_text(x-2*scale_,y-row,"╰╮│╭╯",0x77985d);
    world_text(x-3*scale_,y-2*row,active?" ╭▲▲╮ ":warning?"╲     ╱":"╰─┬┬─╯",jaw);
    if(active)world_text(x-3*scale_,trap.area.top()," ╰▼▼╯ ",jaw);
    if(!active&&!warning)return;
    const double age=active?trap.cycle(now):trap.cycle(now)-PulseHazard::warning_start;
    for(int i=0;i<8;++i) {
      const double spread=.25+age*7.;
      const double dx=std::sin(i*4.56)*spread;
      const double lift=.8+std::fmod(age*9.+i*.27,2.1);
      world_text(x+dx,y-lift,active?"✦":i%2==0?"·":"⠄",jaw);
    }
  }

  void draw_leaf_ferry(const MovingPlatform &platform,const Rect &leaf) {
    const int cells=std::max(4,int(leaf.w/scale_));
    const int middle=cells/2;
    const double row=aspect_*scale_;
    std::string rim="╶",veins="╲";
    for(int i=1;i<cells-1;++i) {
      rim+="━";
      veins+=i==middle?"╿":i%4==2?(i<middle?"╲":"╱"):"▒";
    }
    const auto [start,deck]=screen(leaf.x,leaf.y);
    for(int col=1;col<cells-1;++col)
      structure_cell(start+col,deck+1," ",0x598962,0x3b5f42);
    world_text(leaf.x,leaf.y,rim+"╴",0xb6d778);
    world_art(leaf.x,leaf.y+row,{veins+"╱"},0x638b55);
    const int inset=std::max(1,cells/6);
    std::string underside="╰";
    for(int i=inset+1;i<cells-inset-1;++i)underside+=i==middle?"┬":"─";
    world_art(leaf.x+inset*scale_,leaf.y+2*row,{underside+"╯"},0x789759);
    const double travel=(1+platform.offset(state_.elapsed))*.5;
    const int glint=1+int(travel*(cells-3));
    world_text(leaf.x+glint*scale_,leaf.y,"━",0xd5eda9);
  }

  static constexpr uint32_t ChuteLampReady=0xa9db8b,ChuteLampWaiting=0x78989a;

  void draw_leaf_chute(const MovingPlatform &platform) {
    const double start=platform.base.x-platform.dx+platform.base.w*.5;
    const double end=platform.base.x+platform.dx+platform.base.w*.5;
    const double upper=platform.base.y-platform.dy,lower=platform.base.y+platform.dy;
    const double row=aspect_*scale_;
    const auto trough_y=[&](double x) {
      return upper+(lower-upper)*(x-start)/(end-start)+2*row;
    };
    constexpr uint32_t water=0x174e63,foam=0xa8e4ed;
    constexpr int ripple_length=13;
    const int phase=int(std::fmod(state_.elapsed*8.5/scale_,ripple_length));
    int column=0;
    for(double x=start;x<=end;x+=scale_,++column) {
      const double y=trough_y(x);
      const auto [sx,sy]=screen(x,y-row);
      const int next_y=screen(x+scale_,trough_y(x+scale_)-row).second;
      const bool drop=next_y>sy;
      const int ripple=(column+ripple_length-phase)%ripple_length;
      const char *glyph=ripple==0?"≈":ripple<=2?"∿":drop?"╲":"─";
      if(sy>=4&&sy<rows_-3)put(sy,sx,{glyph,Color::Text,false,false,0,ripple<=2?foam:0x62b9cd,water});
      world_text(x,y,drop?"╲":"─",0x6d947f);
      world_text(x,y+row,drop?"╲":"━",0x5c7873);
    }
    draw_scenery_pipe({{54,38},{54,trough_y(start)},{start,trough_y(start)}},0x718c7e);
    // Raise the downstream lamp above the arriving leaf and its rider.
    const double lower_lamp=lower-2.4;
    draw_scenery_pipe({{end,lower_lamp},{end,46}},0x718c7e);
    const int dock=platform.stop(state_.elapsed);
    prop_art(53.,38.,{"┌─┐",dock==-1?"│→│":"│○│","└┬┘"," │ "},
      dock==-1?ChuteLampReady:ChuteLampWaiting);
    prop_art(end,lower_lamp,{"┌─┐",dock==1?"│←│":"│○│","└┬┘"},
      dock==1?ChuteLampReady:ChuteLampWaiting);
  }

  void draw_launch_bloom(const Rect &pod,size_t index) {
    const auto [left,y]=screen(pod.x,pod.y);
    const int right=screen(pod.right(),pod.y).first-1;
    const int center=(left+right)/2;
    const auto [root,base]=screen(grid_.template_id==59?48.:47.,50.);
    const double age=state_.elapsed-state_.last_spring_time;
    const bool sprung=state_.last_spring==int(index)&&age<.38;
    const int lip=y+int(sprung&&age<.07);
    for(int r=lip+1;r<base&&r<rows_-3;++r) {
      const double u=double(r-lip)/std::max(1,base-lip);
      const int stem=center+int(std::round((root-center)*u));
      structure_cell(stem,r,root>center?"╲":"║",0x6da052,0x324d35);
      structure_cell(stem-1,r,"▐",0x52733b);
      if(r==base-1||r==lip+2)for(int side:{-1,1}) {
        structure_cell(stem+side*2,r,side<0?"╲":"╱",0x96b959);
        structure_cell(stem+side*3,r-1,side<0?"◓":"◒",0x759d4c);
      }
    }
    for(int col=left;col<=right;++col) {
      const int edge=std::min(col-left,right-col);
      if(lip>=4&&lip<rows_-3)
        put(lip,col,{edge==0?(col<center?"╲":"╱"):col==center?"●":"▀",
          Color::Text,false,false,0,edge<2?0xf9aa77u:0xffe486u,edge<2?0x963c41u:0xc35f41u});
      if(edge>0)structure_cell(col,lip+1,"▀",edge<3?0xab5250:0xb27447);
    }
    if(sprung)for(int side:{-1,1})
      structure_cell(center+int(side*(2+10*age)),lip-1-int(10*age),age<.2?"✧":"·",0xffd66e);
    else structure_cell(center,y-1,"↑",0xffdf83);
  }

  void draw_garden_pod(const Rect &pod) {
    const double row=aspect_*scale_;
    const int cells=std::max(3,int(std::round(pod.w/scale_)));
    const double x=pod.x+(pod.w-cells*scale_)*.5;
    std::string shell,stem;
    for(int i=1;i<cells-1;++i) {
      shell+=i==cells/2?"●":"─";
      stem+=i==cells/2?"┬":"─";
    }
    for(double y=pod.y+row;y<pod.bottom();y+=row)
      world_art(x+(cells/2)*scale_,y,{"│"},0x6d935c);
    world_art(x,pod.y,{"╰"+stem+"╯"},0x6d935c);
    world_art(x,pod.y-row,{"╭"+shell+"╮"},0xb9d77b);
  }

  static constexpr std::pair<double,double> PlanterLowerSignal{58.,48.},PlanterUpperSignal{69.4,41.};
  static constexpr uint32_t PlanterSignalReady=0xc1dfa2,PlanterSignalWaiting=0x77918b;

  void draw_hanging_planter_frame(const MovingPlatform &platform) {
    const double pivot=platform.swing_pivot,y=platform.base.y;
    const double row=aspect_*scale_;
    constexpr uint32_t iron=0x67877b;
    draw_scenery_pipe({{pivot-3.,48.},{pivot-3.,y-row},{pivot+3.,y-row},
      {pivot+3.,48.}},iron);
    world_text(pivot-2*scale_,y-row,"╞═══╡",iron);
    world_text(pivot,y-row,"┬",iron);
    world_text(pivot,y,"◉",0xbacaa0);
    const int stop=platform.stop(state_.elapsed);
    const bool ready=stop==-1;
    const auto [lower_x,lower_y]=PlanterLowerSignal;
    draw_scenery_pipe({{lower_x,lower_y},{lower_x,lower_y-2.8}},iron);
    prop_art(lower_x,lower_y-4.3,{"╭─╮",ready?"│→│":"│○│","╰┬╯"},
      ready?PlanterSignalReady:PlanterSignalWaiting);
    // The upper light hangs from the lip the courier jumps onto.
    const auto [upper_x,upper_y]=PlanterUpperSignal;
    draw_scenery_pipe({{upper_x,upper_y},{upper_x,upper_y+1.}},iron);
    prop_art(upper_x,upper_y+3.4,{"╭┴╮",stop==1?"│↗│":"│○│","╰─╯"},
      stop==1?PlanterSignalReady:PlanterSignalWaiting);
  }

  void draw_hanging_planter(const MovingPlatform &platform,const Rect &deck) {
    const double row=aspect_*scale_;
    const auto [pivot_x,pivot_y]=screen(platform.swing_pivot,platform.base.y);
    constexpr uint32_t rope=0x9bb5a2;
    // Join each rim attachment to the pivot in cell space. Long horizontal
    // steps use straight segments between corners so the straps stay intact.
    for(double tie:{deck.left()+scale_,deck.right()-scale_}) {
      const auto [tie_x,tie_y]=screen(tie,deck.y);
      const int rise=std::max(1,tie_y-pivot_y);
      int previous=pivot_x;
      for(int y=1;y<rise;++y) {
        const int x=int(std::lround(std::lerp(double(pivot_x),double(tie_x),double(y)/rise)));
        if(pivot_y+y>=4&&pivot_y+y<rows_-3) {
          for(int segment=previous;segment<x-1;++segment)paint_text(pivot_y+y,segment,"─",rope);
          if(x>previous)paint_text(pivot_y+y,x-1,"╲",rope);
          paint_text(pivot_y+y,x,x==previous?"│":"╲",rope);
        }
        previous=x;
      }
    }
    const int cells=std::max(4,int(std::round(deck.w/scale_)));
    std::string rim="╞",soil="╲",leaves=" ";
    for(int i=1;i<cells-1;++i) {
      rim+="═";
      soil+="▒";
      leaves+=i%3==1?"♣":" ";
    }
    rim+="╡";soil+="╱";
    world_art(deck.x,deck.y+row,{soil},0x9f8165);
    world_art(deck.x,deck.y-row,{leaves},0x88a87b);
    world_text(deck.x,deck.y,rim,0xcfe5a2);
  }

  bool draw_irrigation_wheel() {
    const auto first=std::find_if(grid_.platforms.begin(),grid_.platforms.end(),
      [](const MovingPlatform &platform){return platform.irrigation_scoop;});
    if(first==grid_.platforms.end())return false;
    const double x=first->base.x+first->base.w*.5,y=first->base.y;
    if(screen(22,y).first>=cols_||screen(54,y).first<0)return true;
    constexpr uint32_t iron=0x668e86, brass=0xc5a36d;
    const double row=aspect_*scale_;
    world_art(26-4*scale_,32-3*row,{"╭───────╮","│≈≈≈≈≈≈≈│","╰───╥───╯"},iron);
    draw_scenery_pipe({{26,32},{46,32},{46,34}},iron);
    draw_pipe_drip(46,34,y+first->dy+1,.27);
    draw_scenery_pipe({{x-4,y+first->dy+3},{x-4,y+first->dy+5},{53,y+first->dy+5}},iron);
    const auto stroke=[](double dx,double dy) {
      return std::abs(dx)>2*std::abs(dy)?"━":std::abs(dy)>2*std::abs(dx)?"┃":dx*dy>0?"╲":"╱";
    };
    for(int i=0;i<64;++i) {
      const auto rim=first->at(first->period*i/64.);
      const auto next=first->at(first->period*(i+1)/64.);
      world_text(rim.x+rim.w*.5,rim.y,stroke((next.x-rim.x)/scale_,(next.y-rim.y)/row),iron);
    }
    for(const auto &platform:grid_.platforms)if(platform.irrigation_scoop) {
      const auto deck=platform.at(state_.elapsed);
      const double dx=deck.x+deck.w*.5-x,dy=deck.y-y;
      const int cells=int(std::ceil(std::max(std::abs(dx)/scale_,std::abs(dy)/row)));
      const char *spoke=stroke(dx/scale_,dy/row);
      for(int cell=1;cell<cells;++cell) {
        const double fraction=double(cell)/cells;
        world_text(x+fraction*dx,y+fraction*dy,spoke,brass);
      }
    }
    world_text(x,y,"⊕",brass);
    return true;
  }

  void draw_seed_tray_frame(const MovingPlatform &platform) {
    const auto &base=platform.base;
    const auto deck=platform.at(state_.elapsed);
    const double crown=base.y-platform.dy-3.;
    const double row=aspect_*scale_;
    const double pulley=base.x+base.w*.5;
    const double counterweight_x=base.x-1.5;
    const double counterweight_y=2*base.y-deck.y;
    constexpr uint32_t rail=0x638478, rope=0x9e967b;
    for(double x=counterweight_x;x<=base.right();x+=scale_)world_text(x,crown,"═",rail);
    world_text(counterweight_x,crown,"╭",rail);
    world_text(base.right()-scale_,crown,"╮",rail);
    world_text(pulley,crown,"◉",rope);
    for(double y=crown+row;y<=base.y+platform.dy;y+=row)
      world_text(base.right()-scale_,y,"║",rail);
    for(double y=crown+row;y<deck.y;y+=row)world_text(pulley,y,"│",rope);
    for(double y=crown+row;y<counterweight_y;y+=row)world_text(counterweight_x,y,"│",rope);
    world_text(counterweight_x,counterweight_y,"▣",rope);
    const int dock=platform.stop(state_.elapsed);
    for(int side:{-1,1})
      world_text(base.right()+scale_,base.y+side*platform.dy,
        dock==side?"●":"○",dock==side?0xbfe8a5:rail);
  }
  void draw_seed_tray(const Rect &deck) {
    const int width=std::max(3,int(deck.w/scale_));
    std::string lip="╞",slats="╰";
    for(int i=0;i<width-2;++i) {
      lip+="═";
      slats+=i%2==0?"▥":"─";
    }
    lip+="╡";slats+="╯";
    world_text(deck.x,deck.y,lip,0xf0cb82);
    world_text(deck.x,deck.y+aspect_*scale_,slats,0xb19b6d);
  }
  void draw_irrigation_scoop(const Rect &deck) {
    const int cells=std::max(3,int(std::round(deck.w/scale_)));
    std::string rim="╓",body="╰";
    for(int cell=1;cell<cells-1;++cell){rim+="━";body+="≈";}
    world_text(deck.x,deck.y,rim+"╖",0xc7e3a5);
    world_art(deck.x,deck.y+aspect_*scale_,{body+"╯"},0x82bec0);
  }

  void draw_irrigation_bucket(const MovingPlatform &platform,const Rect &deck) {
    const double row=aspect_*scale_, elapsed=state_.elapsed;
    const double left=deck.x+2*scale_, right=deck.right()-3*scale_;
    const double head=platform.base.y-std::abs(platform.dy)-2*row;
    const double drain=platform.base.y+std::abs(platform.dy)+5*row;
    constexpr uint32_t frame_color=0x547b73, rim_color=0xc7e3a5, water_color=0x70afb0;
    draw_scenery_pipe({{left,drain},{left,head},{right,head},{right,drain}},frame_color);
    const int span=std::max(2,int(std::round((right-left)/scale_))-1);
    std::string trough="╰";
    for(int cell=0;cell<span;++cell)trough+="─";
    world_art(left,drain,{trough+"╯"},frame_color);
    world_art(left,head,{"◉"},frame_color);
    world_art(right,head,{"◉"},frame_color);

    const double center=deck.x+deck.w*.5;
    world_art(center-7*scale_,deck.y+row,{"╲            ╱"," ╰────┬─────╯","      ╨"},frame_color);
    const double age=std::fmod(elapsed+platform.phase,.87);
    const double lip=platform.at(std::max(0.,elapsed-age)).y+3*row;
    const double drop=lip+4*age*age;
    if(drop>deck.y+3.5*row&&drop<drain)
      world_art(center-scale_,drop,{age<.45?"·":"╵"},water_color);
    world_art(center-5*scale_,deck.y+row,{"≈≈≈≈≈≈≈≈≈"},water_color);
    std::string rim="╞";
    for(int cell=1;cell<int(deck.w/scale_)-1;++cell)rim+="━";
    world_text(deck.x,deck.y,rim+"╡",rim_color);
    const double rise=deck.y-platform.at(elapsed+.05).y;
    world_art(right,deck.y+row,{rise>.025?"↑":rise<-.025?"↓":"◆"},rim_color);
  }

  void draw_garden_trunk_stairs() {
    const auto &stairs=iceworld::pattern(53);
    const double row=aspect_*scale_;
    const auto trunk_x=[](double y) { return 47.+5.*std::sin((y-9.)*.088)+.1*y; };
    const auto bark=[&](double y,double left,double right,uint32_t shade,uint32_t edge,bool trunk) {
      const auto [start,row_index]=screen(left,y);
      const int width=int(std::ceil((right-left)/scale_));
      if(width<=0||row_index<4||row_index>=rows_-3)return;
      const int grain_start=int(std::floor(left/scale_));
      for(int x=std::max(0,start);x<std::min(cols_,start+width);++x) {
        const auto &base=buffer_[row_index][x];
        if(base.color==Color::Solid||base.color==Color::Player||base.color==Color::Hazard)continue;
        const int index=x-start;
        const int seam=(grain_start+index)%11;
        const bool left_edge=index==0,right_edge=index==width-1;
        const char *grain=trunk?(seam==2||seam==3?"│":seam==8?"╎":"░"):
          (seam==2?"╱":seam==8?"╲":"▒");
        if(left_edge)grain=trunk?"╎":"╲";
        if(right_edge)grain=trunk?"│":"╱";
        put(row_index,x,{grain,Color::Decor,false,false,0,left_edge||right_edge?edge:shade});
      }
    };
    const auto graft=[&](const iceworld::Pad &ledge) {
      const double center=ledge.x+ledge.w*.5;
      if(!grid_.solid_at(int(center),ledge.y))return;
      const double lip=ledge.y+(grid_.solid_at(int(center),ledge.y+1)?2.:1.);
      const double joint=std::min(61.8,lip+std::clamp(std::abs(center-trunk_x(lip))*.27,3.,10.));
      if(joint<=lip)return;
      const double root=trunk_x(joint);
      for(double y=lip;y<=joint;y+=row) {
        const double t=std::clamp((y-lip)/(joint-lip),0.,1.);
        const double next=std::min(1.,t+row/(joint-lip));
        const double from=std::lerp(center,root,t*t);
        const double to=std::lerp(center,root,next*next);
        const double radius=std::lerp(ledge.w*.26,1.7,t);
        bark(y,std::min(from,to)-radius,std::max(from,to)+radius,0x3c4c37,0x606d4b,false);
      }
    };
    for(const auto &ledge:stairs.path)graft(ledge);
    for(const auto &ledge:stairs.optional)graft(ledge);
    for(double y=8.;y<62.;y+=row) {
      const double center=trunk_x(y);
      const double radius=3.1+y*.026+std::max(0.,y-52.)*.19;
      bark(y,center-radius,center+radius,0x475140,0x71815b,true);
    }
  }

  void draw_garden_landmarks() {
    const auto &d=iceberg::Districts[4];double clock=state_.adventure.presentation_time;
    auto greenhouse=[&](double x,double y){world_art(x,y,{
      "          ╭───────────╮","      ╭───┼─────┬─────┼───╮","   ╭──┤   │     │     │   ├──╮",
      "  ╱   │   │     │     │   │   ╲"," ╱────┼───┼─────┼─────┼───┼────╲",
      "│     │   │     │     │   │     │","│     │   │     │     │   │     │",
      "├─────┼───┼─────┼─────┼───┼─────┤","│     │   │     │     │   │     │",
      "│     │   │     │     │   │     │","╰─────┴───┴─────┴─────┴───┴─────╯"},0x426257);};
    auto bed=[&](double x,double y){
      const double row=aspect_*scale_;
      back_facade(x,y+6*row,25,3,0x1e3731);
      for(int post:{3,21})for(int depth=6;depth<18;++depth) {
        const double ax=x+post*scale_,ay=y+depth*row;
        if(grid_.solid_at(int(ax),int(ay)))break;
        world_art(ax,ay,{depth%5?"║":"╪"},0x517065);
      }
      world_art(x,y,{
      "    ╭╮     ╭─╮      ╭╮","  ╭─╯╰╮  ╭─╯ ╰╮  ╭─╯╰╮","   ╲│╱     ╲│╱     ╲│╱",
      "╭───┴───────┴───────┴───╮","│ ░░░░░░░░░░░░░░░░░░░░░ │","╰──┬─────────────────┬──╯"},d.stone);};
    auto wheel=[&](double x,double y){
      world_art(x,y,{"      ╭────────╮","   ╭──┤        ├──╮","  ╱   │        │   ╲"," │    ╰────────╯    │"," │                  │","  ╲   ╭────────╮   ╱","   ╰──┤        ├──╯","      ╰────────╯"},d.stone);
      static const char *spokes[]={"╲ │ ╱","─ ◉ ─","╱ │ ╲","╶ ⊕ ╴"};world_text(x+7,y+3.5*aspect_*scale_,spokes[int(clock*3)%4],d.accent);
    };
    if(grid_.room_role==iceberg::RoomRole::Settlement) {
      greenhouse(3,29);greenhouse(70,13);greenhouse(110,27);
      bed(9,43);bed(29,33);bed(73,27);bed(116,33);
      for(double x:{10.6,13.8,17.4})
        world_art(x,43+aspect_*scale_,{"●"},0xd88353);
      world_art(49,30,{"    ╭──────╮","╭───┤ ░░░░ ├───╮","│   │ ░░░░ │   │","│   ╰──┬───╯   │","│      ║       │","╰══════╩═══════╯"},d.stone);
      world_art(96,39,{"╭────────────────────╮",tr("│  ZAMYKAĆ ZA SOBĄ   │","│ CLOSE BEHIND YOU   │"),"╰─────────┬──────────╯","          │"},d.light);
    } else if(grid_.template_id==53) {
      draw_garden_trunk_stairs();
    } else {
      for(size_t i=0;i<grid_.route_points.size();++i){auto [x,y]=grid_.route_points[i];
        if((grid_.template_id==50||grid_.template_id==57)&&std::any_of(grid_.platforms.begin(),grid_.platforms.end(),[&](const MovingPlatform &p){
          return p.base.y==y&&p.base.x<=x&&x<p.base.right();
        }))continue;
        if(i%3==0)greenhouse(x-8,y-11*aspect_*scale_);
        if(i%3==1)bed(x-5,y+2);
        if(i%3==2)world_art(x,y+2,{"╲       ╱"," ╲ ╭─╮ ╱","  ╲│ │╱","   │ │","  ╱│ │╲"," ╱ ╰─╯ ╲"},d.shadow);
      }
      int id=grid_.template_id;
      if(id==49)world_art(36,8,{"    ╭───╮","╭───┤   ├────╮","╰╮  │   │   ╭╯"," │╲ │   │ ╱ │"," │ ╲│   │╱  │"," │  │   │   │","╭╯  │   │   ╰╮","╰───┤   ├────╯","    │   │","    │   │","   ╱│   │╲","  ╱ ╰───╯ ╲"},d.stone);
      if(id==55||id==52)world_art(46,47,{"╭────────────────────────────────╮","│  ≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋≋   │","│     ╲        ╲        ╲        │","╰────────────────────────────────╯"},d.shadow);
      if(id==52&&!grid_.growth.empty()) {
        draw_scenery_pipe({{81.5,40.5},{81.5,44},{86,44},{86,42}},0x5f8790);
        world_art(85,41.5,{"╔═╗","║░║","╚╤╝"},0x8bb3a2);
      }
      if(id==55&&!grid_.water_basins.empty()) {
        draw_scenery_pipe({{53,50},{53,53},{74,53},{74,48},{76,48}},0x5f8790);
        world_text(74,47.2,"╔╤╗",0x9dbbb7);
        if(std::fmod(clock,1.25)<.7)world_text(75.2,48.5,"·",0x92e1ec);
      }
      if(id==iceberg::GardenSeedBank)world_art(70,30,{"╭──────────────────────╮","│  ╭─╮   ╭─╮   ╭─╮     │","│  │⠿│   │⠿│   │⠿│     │","│  ╰─╯   ╰─╯   ╰─╯     │","├──────────────────────┤","│  01    02    03      │","╰──────────────────────╯"},d.stone);
      if((id==57&&!draw_irrigation_wheel())||id==81)wheel(88,25);
      if(id==48||id==59)world_art(67,8,{"     ╭───────────────╮","  ╭──┤░░░░░░░░░░░░░░░├──╮","  ╰──┴───────────────┴──╯","    ╲       │       ╱","     ╲      │      ╱"},d.stone);
      for(const auto &platform:grid_.platforms)
        if(platform.swing_length>0.)draw_hanging_planter_frame(platform);
      if(id==51||id==54||id==58)for(int i=0;i<4;++i) {
        const double row=aspect_*scale_,x=35+i*21,y=22-i*2;
        for(double cable:{x,x+8*scale_})for(double cy=y-row;cy>=0;cy-=row)
          world_art(cable,cy,{"│"},0x436456);
        world_art(x,y,{"┬       ┬","│ ╭─╮   │","│╭╯ ╰╮  │","╰┤   ├──╯"," ╰───╯"},d.stone);
      }
    }
    for(const auto &bridge:grid_.growth) {
      const auto &area=bridge.area;
      const double width=bridge.extended_width(grid_.switch_flags);
      const double row=aspect_*scale_;
      world_art(area.x-2,area.bottom(),{"╭─╮","│╭╯","╰╯"},d.stone);
      if(width<=0)continue;
      const double tip=area.x+width;
      constexpr uint32_t leaf=0xa6c780,flower=0xe5d48f;
      for(double x=area.x+1;x+3*scale_<tip;x+=3) {
        world_art(x,area.y-row,{"❧"},leaf);
        world_art(x,area.bottom()+row,{"╲│╱"," │ "," ╰╮"},d.accent);
      }
      const bool complete=width>=std::floor(area.w);
      world_art(tip-scale_,area.y-2*row,{complete?"✿":"❧","╵"},complete?flower:leaf);
    }
    if(grid_.template_id!=50&&grid_.template_id!=57)
      for(const auto &platform:grid_.platforms)if(!platform.icy) {
        const auto r=platform.at(state_.elapsed);
        world_art(r.x,r.y+.7,{"╲──────┬──────╱"," ╲─────┴─────╱"},d.stone);
      }
    // Pollen stays muted and sparse; collision edges remain the brightest layer.
    for(int i=0;i<8;++i)world_text(std::fmod(i*23.1+std::sin(clock*.3+i)*2+grid_.width(),double(grid_.width())),std::fmod(i*8.7+clock*.4,58.),i%2?"⠁":"·",d.shadow);
  }
