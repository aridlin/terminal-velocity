// RenderGrid member: suspended homes have lit windows, balcony rails and
// overhead cables; their silhouettes stay behind solid walking surfaces.
  // The two cages share a head beam and one continuous return cable. The
  // pulley faces track cable travel, including the pause at each landing.
  void draw_balcony_pair(const MovingPlatform &lift,const Rect &deck) {
    const auto [left,floor]=screen(deck.x,deck.y);
    const int end=screen(deck.right(),deck.y).first-1;
    const int axle=(left+end)/2;
    const int beam=screen(0,26.).second;
    const bool west=lift.base.x<50.;
    const bool docked=lift.stop(state_.elapsed)!=0;
    const int rotation=int(std::round(lift.offset(state_.elapsed)*8.))*(west?1:-1);
    const uint32_t cable=0xb69b87,frame=0x856677;
    if(west) {
      const int start=screen(41.,0.).first,finish=screen(64.,0.).first;
      const int first=screen(45.,0.).first,last=screen(60.,0.).first;
      for(int x=start;x<=finish;++x) {
        structure_cell(x,beam-2,x>=first&&x<=last?"─":" ",cable);
        structure_cell(x,beam,(x-start)%6?"═":"╪",frame,0x443146);
        structure_cell(x,beam+1,(x-start)%2?"╱":"╲",0x6a5060,0x35283b);
      }
      for(int x:{start,finish}) {
        const int base=screen(0,x==start?50.:34.).second;
        if(x==start)for(int post=start;post<=first;++post)
          structure_cell(post,base-1,post==start?"╚":"═",frame,0x372b40);
        for(int y=beam;y<base&&y<rows_-3;++y) {
          structure_cell(x,y,(y-beam)%6?"║":"╫",frame,0x372b40);
          structure_cell(x+1,y,"│",0x5d485a);
        }
      }
    }
    for(int y=beam+1;y<floor-3&&y<rows_-3;++y)
      structure_cell(axle,y,(y+rotation)%4?"│":"╫",cable);
    static constexpr const char *spokes[]{"─","╱","│","╲"};
    world_art(deck.x+deck.w*.5-2*scale_,26.-2*scale_*aspect_,{"╭───╮","│   │","╰─┬─╯"},0xc89368,true);
    world_text(deck.x+deck.w*.5,26.-scale_*aspect_,spokes[(rotation+8)%4],0xffdea6);
    for(int x=left;x<=end;++x) {
      const bool side=x==left||x==end;
      structure_cell(x,floor-3,side?(x==left?"╭":"╮"):x==axle?"┴":"─",0xb08474);
      for(int y=floor-2;y<floor;++y)
        structure_cell(x,y,side?"│":y+1==floor?(x-left)%3?"─":"┬":" ",0x966d72,0x312639);
      structure_cell(x,floor+1,side?(x==left?"╰":"╯"):"─",frame,0x4c3546);
    }
    const int width=std::max(3,end-left+1);
    std::string rail="╞";
    for(int i=2;i<width;++i)rail+="━";
    world_text(deck.x,deck.y,rail+"╡",docked?0xffd69d:0xd9a995);
    world_text(deck.x+deck.w*.5,deck.y+scale_*aspect_,docked?"●":"○",docked?0xb7e6ac:0xd9a995);
  }

  void draw_estate_service_line(const Rect &line) {
    // Bolt the clotheslines to brickwork at the nearest end of each run.
    const auto [first,y]=screen(line.x,line.y);
    const int last=first+int(line.w/scale_)-1;
    const bool high=line.y<33.;
    for(int x:{first,last}) {
      const bool west=x==first;
      const double support=grid_.template_id==31?(west?71.:81.):
        high?(west?65.:85.):(west?27.:50.);
      const double floor=grid_.template_id==31?(west?34.:29.):
        high?(west?46.:25.):(west?49.:43.);
      const auto [post,base]=screen(support,floor);
      const int cap=std::min(base-2,y-1);
      for(int r=cap;r<base&&r<rows_-3;++r)structure_cell(post,r,r==base-1?"╨":"║",0x947281);
      for(int i=std::min(x,post);i<=std::max(x,post);++i)
        structure_cell(i,cap,i==post?"╥":"─",0x9b7a82);
      for(int r=cap+1;r<y;++r)structure_cell(x,r,"│",0x947281);
    }
  }

  void draw_estate_balcony(const MovingPlatform &lift,const Rect &deck) {
    if(grid_.template_id==31){draw_balcony_pair(lift,deck);return;}
    const double row=aspect_*scale_;
    const double limit=lift.base.y-lift.dy,center=deck.x+deck.w*.5;
    const int width=std::max(5,int(deck.w/scale_));
    const auto brass=lift.stop(state_.elapsed)?0xe5bfa1:0x9b7b85;
    draw_scenery_pipe({{deck.x,0.},{deck.x,limit-6.},{deck.right()-scale_,limit-6.},
      {deck.right()-scale_,0.}},0x696072);
    for(double y=limit-6.;y<deck.y;y+=row) {
      world_text(deck.x,y,"┆",0x9b7b85);
      world_text(deck.right()-scale_,y,"┆",0x9b7b85);
    }
    for(int i=0;i<width;++i) {
      const double x=deck.x+i*scale_;
      const bool end=i==0||i==width-1;
      world_text(x,deck.y-row,end?"│":i%3==0?"┬":"─",0xa18988);
      world_text(x,deck.y,i==0?"╞":i==width-1?"╡":"━",brass);
      world_text(x,deck.y+row,end?"╲":i%4==2?"╿":"▱",0x856b79);
    }
    world_text(center,deck.y+row,lift.stop(state_.elapsed)?"●":"○",brass);
  }

  void draw_falling_masonry(const PulseHazard &cornice) {
    const bool warns=cornice.warning(state_.elapsed),drops=cornice.active(state_.elapsed);
    const auto &area=cornice.area;
    const double row=aspect_*scale_,x=area.x+area.w*.5;
    draw_scenery_pipe({{area.x-1.6,0.},{area.x-1.6,area.y-row},{area.right()+1.6,area.y-row}},0x78636f);
    world_art(area.x-.8,area.y-row,{"╞╪═╪╡",warns?" ▒┊▒ ":" ▒╲▒ "},warns?0xe9bd94:0x9e7e86);
    if(!warns&&!drops)return;
    const Rect falling=cornice.damage_area(state_.elapsed);
    const double cycle=cornice.cycle(state_.elapsed);
    if(drops)world_art(falling.x,falling.y,{"◢▒◣","╰█╯"},0xec8a86);
    for(int i=0;i<6;++i) {
      const double age=warns?cycle-PulseHazard::warning_start:cycle;
      const double distance=std::fmod(age*(warns?13.:22.)+i*.37,1.);
      const double y=warns?area.y+.2+2.5*distance:falling.y-1.4*distance;
      world_text(x+std::sin(i*5.3)*(.35+.5*distance),y,i%3==0?"▪":"·",warns?0xf0c49d:0xc98785);
    }
  }

  void draw_estate_clothesline(const Rect &line,size_t index) {
    if(grid_.template_id==26||grid_.template_id==31)draw_estate_service_line(line);
    const double row=aspect_*scale_;
    const auto count=int(line.w/scale_);
    std::string rope="╞";
    for(int column=2;column<count;++column)rope+="─";
    rope+="╡";
    world_text(line.x,line.y,rope,0xe6bb8d);
    world_text(line.x,line.y-row,"┬",0x9c8198);
    world_text(line.right()-scale_,line.y-row,"┬",0x9c8198);
    for(int garment=0;garment<3;++garment) {
      const double x=line.x+line.w*(.18+.27*garment);
      const bool blown=std::sin(state_.adventure.presentation_time*3.+garment+index)>.05;
      if(garment==1)
        world_art(x,line.y+row,blown?std::vector<std::string>{"┌──┐"," ╲▒│","  ╲┘"}:
          std::vector<std::string>{"┌──┐","│▒▒│","└──┘"},0xc4b9a2);
      else
        world_art(x,line.y+row,blown?std::vector<std::string>{"╭┴┬╮","╰▥╲"," ╵ ╵"}:
          std::vector<std::string>{"╭┴┬╮","╰▥▥╯"," ╵╵ "},garment?0x9bb9c0:0xc38da7);
    }
  }
  void draw_estate_awning(const SpringPad &awning,size_t index) {
    constexpr uint32_t frame=0xb78980,canvas=0xad6675,stripe=0xe8c79d;
    const double row=aspect_*scale_;
    const double support_y=awning.y+row;
    const bool bazaar=grid_.template_id==29;
    const double anchor_x=bazaar?(index==0?40.:65.):awning.x<50.?43.:63.;
    const double anchor_y=bazaar?(index==0?48.:35.):awning.x<50.?49.:36.;
    draw_scenery_pipe({{anchor_x,anchor_y},{anchor_x,support_y},{awning.right()-scale_,support_y}},frame);

    if(bazaar) {
      const double center=awning.x+awning.w*.5;
      const double foot=index==0?center:68.;
      draw_scenery_pipe({{foot,support_y},{foot,index==0?48.:45.}},0x885766);
      world_art(center-4*scale_,support_y+row,{" ◒ ▧ ◒ ","╞═════╡"},0xc28762);
    }
    const double age=state_.elapsed-state_.last_spring_time;
    const bool moving=state_.last_spring==int(index)&&age<.24;
    const int cells=std::max(4,int(awning.w/scale_));
    const int center=cells/2;
    for(int i=0;i<cells;++i) {
      const double x=awning.x+i*scale_;
      const bool edge=i==0||i==cells-1;
      const bool bowed=moving&&age<.085&&!edge;
      const double y=awning.y+(bowed?row:0.);
      const auto [col,top]=screen(x,y);
      const bool pale=i/3%2==0;
      const char *lip=edge?(i==0?"╭":"╮"):bowed?(i<center?"╲":"╱"):"━";
      if(top>=4&&top<rows_-3)
        put(top,col,{lip,Color::Text,false,false,0,pale?stripe:0xf19589u,pale?0xad7857u:0x9d4537u});
      world_art(x,y+row,{edge?"│":"▀"},pale?stripe:canvas);
    }
    if(moving&&age>=.085)
      world_art(awning.x+center*scale_,awning.y-row,{age<.16?"✧":"·"},stripe);
  }

  void draw_estate_landmarks() {
    const auto &d=iceberg::Districts[2];
    if(grid_.room_role==iceberg::RoomRole::Settlement) {
      back_facade(2,33+11*aspect_*scale_,36,9,0x302339);
      back_facade(2+4*scale_,33+2*aspect_*scale_,28,2,0x493244);
      world_art(2,33,{"    ╭──────────────────────────╮","    │   OSIEDLE  P A R A P E T │","╭───┴──────────────────────────┴───╮","│  ╭───╮   ╭───╮   ╭───╮   ╭───╮   │","│  │ ░ │   │ ░ │   │ ░ │   │ ░ │   │","│  ╰───╯   ╰───╯   ╰───╯   ╰───╯   │","├──────────────────────────────────┤","│  ╭──────╮    ╭──────────────╮    │","│  │  02  │    │ ▯  ▯  ▯  ▯  │     │","│  ╰──────╯    ╰──────────────╯    │","╰──┬──────────────────────────┬────╯","   ║                          ║"},0xa7829e);
      for(int i=0;i<4;++i)
        world_art(2+(5+8*i)*scale_,33+4*aspect_*scale_,{"▐▌"},i%3==0?0xe7ac70:0x785972);
      // Two hanging stays continue behind the arcade to the pavement.
      for(double x:{2+3*scale_,2+30*scale_})
        for(double y=33+11*aspect_*scale_;y<48;y+=aspect_*scale_)
          world_art(x,y,{"║"},0x71546c);
      world_art(39,26,{"       ╱╲                ╱╲","  ╭───╱──╲──────────────╱──╲──╮","  │  ╭────╮  ╭────╮  ╭────╮  │","  │  │ ░░ │  │ ░░ │  │ ░░ │  │","  │  ╰────╯  ╰────╯  ╰────╯  │","  ├───────────────────────────┤","  │   SPÓŁDZIELNIA PARAPET    │","  │   ╭──╮    ╭──────────╮    │","  │   │  │    │ ≋≋≋≋≋≋≋  │    │","  │   │○ │    ╰──────────╯    │","  ╰───┴──┴────────────────────╯"},d.stone);
      world_art(79,34,{"   ╭─────────────╮","   │  PĘTLA  02  │","   ╰──────┬──────╯","   ╭──────┴──────╮","   │  ▯ ▯ ▯ ▯ ▯  │","   ╰──◉──────◉───╯","══════════════════════"},d.accent);
      world_art(104,26,{"╭──────────────╮","│ ░░ ░░  ░░ ░░ │","│              │","│  ╭─╮    ╭─╮  │","╰──┴─┴────┴─┴──╯"},d.stone);
      world_art(20,32,{"╥───────────────╥","║  ╭╮   ╭──╮    ║","║  ││   │  │    ║","║  ╰╯   ╰──╯    ║"},int(state_.elapsed*2)%2?0x9c8198:0x887486);
      if(state_.adventure.quests[3]==3)world_art(55,28,{"╱╲   ╱╲   ╱╲","││   ││   ││","╨╨═══╨╨═══╨╨"},0xc7d6a4);
      return;
    }
    for(size_t i=0;i<grid_.route_points.size();++i) {
      auto [x,y]=grid_.route_points[i];
      if(!grid_.masonry_at(int(x),int(y)))continue;
      if(i%2==0) {
        const double cornice=y-14*aspect_*scale_;
        back_facade(x-5+3*scale_,y,27,13,0x231e31);
        world_art(x-5,cornice,{
          "        ╱╲             ╱╲",
          "   ╭───╱──╲───────────╱──╲───╮",
          "   │ ╭────╮ ╭────╮ ╭────╮    │",
          "   │ │ ░░ │ │ ░░ │ │ ░░ │    │",
          "   │ ╰────╯ ╰────╯ ╰────╯    │",
          "   ├─────────────────────────┤",
          "   │ ╭────╮ ╭────╮ ╭────╮    │",
          "   │ │ ░░ │ │    │ │ ░░ │    │",
          "   │ ╰────╯ ╰────╯ ╰────╯    │",
          "   ├─────────────────────────┤",
          "   │ ╭──────╮  ╭──────╮      │",
          "   │ │      │  │  ░░  │      │",
          "   │ │    ○ │  ╰──────╯      │",
          "   ╰─┴──────┴────────────────╯"},0x604e67);
        for(int level=0;level<2;++level)for(int window=0;window<3;++window) {
          const int flat=int(i)+level*3+window;
          const double glow=std::fmod(state_.adventure.presentation_time+flat*4.2,28.);
          const uint32_t color=glow<10.?0xbd885b:0x564762;
          world_art(x-5+(7+7*window)*scale_,cornice+(3+4*level)*aspect_*scale_,{"▐▌"},color);
        }
      }
      // Tie the rear apartment bays to the slab above them.
      if(i%3!=2) {
        const double left=x-(i%3==0?5.:3.);
        const int width=i%3==0?25:19;
        const double cap=y+1.8;
        back_facade(left,cap+6*aspect_*scale_,width,6,0x302438);
        for(double edge:{left,left+(width-1)*scale_})
          draw_scenery_pipe({{edge,y+1.},{edge,cap+6*aspect_*scale_}},0x755976);
      }
      if(i%3==0)world_art(x-5,y+1.8,{"╔═══════════════════════╗","║  ╭───╮  ╭───╮  ╭───╮  ║","║  │ ░ │  │ ░ │  │ ░ │  ║","║  ╰───╯  ╰───╯  ╰───╯  ║","╟───────────────────────╢","║ ╲                   ╱ ║","║  ╲                 ╱  ║","    ╲               ╱"},d.stone);
      else if(i%3==1)world_art(x-3,y+1.8,{"┬─────────────────┬","│ ┌─────┐ ┌─────┐ │","│ │ ░░░ │ │ ░░░ │ │","│ └─────┘ └─────┘ │","├─┬─┬─┬─┬─┬─┬─┬─┬─┤","╰─┴─┴─┴─┴─┴─┴─┴─┴─╯","  ╲             ╱"},d.shadow);
      if(i%4==2)world_art(x-3,y-4*aspect_*scale_,{"╭──────╮ ╭──────╮","│ ▯  ▯ │ │ ▯  ▯ │","╰──┬───╯ ╰──┬───╯","   │        │"},d.stone);
    }
    if(grid_.template_id==76)world_art(3,47,{"╭─────────────────────────╮",tr("│  PRZYSTANEK SZKOLENIOWY │","│     PRACTICE STOP       │"),"╰───────────┬─────────────╯","            │"},d.light);
    if(grid_.template_id==77) {
      world_art(126,24,{"      ╭───────────────╮","  ╭───┤  ROZDZIELNIA  ├───╮","  │   ╰───────────────╯   │","  │ ╭────╮ ╭────╮ ╭────╮ │","══╡ │ ▯▯ │ │ ▯▯ │ │ ▯▯ │ ╞══","  │ ╰────╯ ╰────╯ ╰────╯ │","  ╰─────╥─────────╥──────╯","        ║         ║"},d.accent);
      if(grid_.switch_flags==7)world_art(51,13,{"╭────────────────────────╮",tr("│  NASTĘPNY: ARCHIWUM    │","│  NEXT STOP: ARCHIVE    │"),"╰────────────────────────╯"},d.light);
    }
    if(grid_.template_id>=24&&grid_.template_id<36) {
      const auto &layout=iceworld::pattern(grid_.template_id);auto p=layout.path[layout.path.size()/2];
      const auto backdrop=iceworld::estate_backdrop(grid_);
      switch(grid_.template_id%12) {
      case 0:case 8:world_art(backdrop.anchor.x,backdrop.anchor.y,{"╭──────────────────────╮","│ 02  →  →  →  →  →  → │","├──────────────────────┤","│  ▥▥▥▥▥▥   ▥▥▥▥▥▥     │","╰───────────┬──────────╯","            │"},d.accent);break;
      case 1:
        if(grid_.solid_at(iceworld::EstateStairwellWalls.front()[0],iceworld::EstateStairwellWalls.front()[1])) {
          draw_estate_stairwells();
          break;
        }
        [[fallthrough]];
      case 6:world_art(p.x-2,p.y-6,{"╔════════════════╗","║  ╲ ▯ ▯ ▯ ▯ ╱   ║","║   ╲       ╱    ║","║    ╲     ╱     ║","║     ╲   ╱      ║","║      ╳         ║"},d.stone);break;
      case 2:world_art(p.x,p.y-7,{"╥─────────────────────────╥","║  ╭─╮  ╭──╮   ╭───╮      ║","║  │ │  │  │   │   │      ║","║  ╰─╯  ╰──╯   ╰───╯      ║"},0xb098aa);break;
      case 4:world_art(p.x,p.y-5,{"╭─────────────────────╮","│ ░░  11   ░░░░░░░░░░ │","├─┬─┬─┬─┬─┬─┬─┬─┬─┬─┬─┤","╰─┴─┴─┴─┴─┴─┴─┴─┴─┴─┴─╯"},d.light);break;
      case 5:world_art(p.x,p.y-6,{"  ╱╲╱╲╱╲╱╲╱╲╱╲╱╲╱╲"," ╱________________╲"," │ ▱▱ ▱▱ ▱▱ ▱▱ ▱▱ │"," ├────────────────┤"," │   │        │   │"},d.accent);break;
      case 7:world_art(backdrop.anchor.x,backdrop.anchor.y,{" ╥               ╥"," ║ ╭───────────╮ ║"," ║ │  ▒▒▒▒▒▒▒  │ ║"," ║ │  ▒▒▒▒▒▒▒  │ ║"," ║ ╰─────┬─────╯ ║"," ║       │       ║"},d.stone);break;
      case 9:
        if(iceworld::has_estate_gutter(grid_))draw_estate_gutters();
        else world_art(p.x-2,p.y-8,{"╔══╗","║  ║","║  ╚══════╗","╚══════╗  ║","       ║  ║","       ║  ║"},0x657f8a);
        break;
      default:world_art(backdrop.anchor.x,backdrop.anchor.y,{"  ╲│╱    ╲│╱    ╲│╱","   │      │      │","╭──┴──╮╭──┴──╮╭──┴──╮","╰─────╯╰─────╯╰─────╯"},0x9aab85);break;
      }
    }
  }
  void draw_estate_gutters() {
    constexpr uint32_t copper=0xa78e7d;
    const double row=aspect_*scale_;
    for(size_t i=0;i<iceworld::EstateGutterWalls.size();++i) {
      const auto [x,y,w,h]=iceworld::EstateGutterWalls[i];
      const double center=x+w*.5;
      const double inlet=y-row;
      draw_scenery_pipe({{center+(i?6.:-6.),inlet},{center,inlet},{center,double(y)}},copper);
      world_text(center,inlet,i?"╔":"╗",copper);
      for(int segment=0;segment*row<h;++segment)
        world_text(center,y+segment*row,segment>0&&segment%4==0?"╫":"║",copper);
      if(i)draw_pipe_drip(center,y+h+.05,41.,.8);
    }
  }

  void draw_estate_stairwells() {
    const double row=aspect_*scale_;
    constexpr uint32_t plaster=0x88788d,mortar=0xc5a6b9,window=0xc9c088;
    for(size_t tower=0;tower<iceworld::EstateStairwellWalls.size();++tower) {
      const auto [x,y,w,h]=iceworld::EstateStairwellWalls[tower];
      const double wall_face=x+.12,x_back=tower==0?x-9*scale_:x+w-scale_;
      const double cap=y+row*.2;
      const int floors=h>10?3:2;
      const double storey=(h-row)/floors;
      world_art(x_back,cap,{"╭────────╮"},plaster);
      for(int i=0;i<floors;++i) {
        const double floor=cap+row+i*storey;
        world_art(x_back,floor,{"│ ┌────┐ │","│ │░░░░│ │","│ └─┬──┘ │","├───┴────┤"},plaster);
        int phase=int(state_.adventure.presentation_time*.7+i+tower*2)%5;
        if(phase<3)world_art(x_back+3*scale_,floor+row,{phase==0?"░░▒░":"▒░░░"},window);
      }
      world_art(x_back,y+h-row,{"╰──┬───┬─╯"},plaster);
      for(int section=0;cap+section*row<y+h-row*.5;++section)
        world_text(wall_face,cap+section*row,section==0?"╥":section%4==0?"╫":"║",mortar);
    }
  }
