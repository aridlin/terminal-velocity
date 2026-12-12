// Small environmental objects, drawn in the same cells as the architecture.
  void prop_art(double center_x,double feet_y,const std::vector<std::string> &lines,uint32_t color) {
    size_t width=0;for(const auto &line:lines)width=std::max(width,glyphs(line).size());
    world_art(center_x-width*scale_*.5,feet_y-lines.size()*aspect_*scale_,lines,color);
  }
  void token_art(double x,double y,uint32_t color) {
    const auto bounds=token_pickup_bounds(x,y);
    world_art(bounds.x,bounds.y,{" ▄▄▄ ","▐ ▪ ▌"," ▀▀▀ "},color);
    if(int(state_.elapsed*3+x)%9==0)world_text(x-.15,y-.8,"╱",0xf7dfa4);
  }
  void draw_supply_drop(double x,double y) {
    // A feed cable from the ceiling or the first overhead beam. Break the
    // cable at the mount so it can never run through a walkable surface.
    auto [col,top]=screen(x-1.5*scale_,y+1.2-3*aspect_*scale_);
    ++col;
    if(col<0||col>=cols_||top<4)return;
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    const uint32_t wire=blend_light(d.stone,d.light,.28);
    for(int sy=std::min(top-1,rows_-4);sy>=4;--sy) {
      auto &c=buffer_[sy][col];
      if(c.color==Color::Player||c.color==Color::Solid||c.color==Color::Hazard)break;
      structure_cell(col,sy,sy==top-1?"╥":"│",wire);
    }
  }
  void refill_art(double x,double y,bool empty) {
    auto [col,top]=screen(x-1.5*scale_,y+1.2-3*aspect_*scale_);
    const uint32_t light=empty?0x597781:0x8ee0dd;
    const uint32_t glass=empty?0x172732:0x195055;
    for(int r=0;r<3;++r)for(int c=0;c<3;++c) {
      static const char *part[3][3]={{"╭","┴","╮"},{"│","▥","│"},{"╰","─","╯"}};
      const int sx=col+c,sy=top+r;
      if(sx<0||sx>=cols_||sy<4||sy>=rows_-3)continue;
      const auto &under=buffer_[sy][sx];
      if(under.color==Color::Hazard||under.color==Color::Player||under.color==Color::Solid)continue;
      put(sy,sx,{empty&&r==1&&c==1?" ":part[r][c],Color::Text,false,false,0,light,glass});
    }
  }
  void draw_shutter(const Gate &gate,double fraction) {
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    const auto [left,top]=screen(gate.area.x,gate.area.y);
    const int right=screen(gate.area.right()-.001,0).first;
    const int bottom=screen(0,gate.area.bottom()-.001).second;
    if(right<-1||left>cols_||bottom<4||top>=rows_-2)return;
    const int slats=int(std::ceil((bottom-top+1)*fraction));
    const auto steel=blend_light(d.stone,d.light,.31);
    const auto shade=blend_light(d.stone,iceberg_base_background(),.43);
    for(int x=left-1;x<=right+1;++x) {
      bool rail=x<left||x>right;
      if(rail) {
        for(int y=std::max(top,4);y<=bottom&&y<rows_-3;++y)
          structure_cell(x,y,y==bottom?"╨":"║",steel);
      }
      structure_cell(x,top-1,rail?"▣":x==(left+right)/2?"▪":"═",
        rail?steel:slats?d.accent:0x9fe5c6,shade);
      if(rail)continue;
      for(int y=std::max(top,4);y<top+slats&&y<rows_-3;++y) {
        if(x<0||x>=cols_||buffer_[y][x].color==Color::Hazard)continue;
        bool rim=y==top+slats-1;
        put(y,x,{rim?((x-left)%2?"╱":"╲"):x==left?"╞":x==right?"╡":"═",
          Color::Text,false,false,0,rim?d.accent:steel,rim?shade:d.stone});
      }
    }
  }
  void draw_signal_lamp(double x,double floor,bool active) {
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    auto [left,bottom]=screen(x-1.5*scale_,floor-.001);
    // Stop just above the first sample of the platform lip.
    int top=bottom-3;
    if(bottom>=4&&bottom<rows_-3&&left+1>=0&&left+1<cols_&&
       buffer_[bottom][left+1].color==Color::Player)--top;
    uint32_t fire=active?0xffdc92:0x96aab6;
    uint32_t metal=blend_light(d.stone,d.light,.46);
    for(int r=0;r<4;++r)for(int c=0;c<3;++c) {
      static const char *parts[4][3]={{"╭","─","╮"},{"│","▣","│"},{"╰","┬","╯"},{"","╧",""}};
      int sx=left+c,sy=top+r;
      if(!*parts[r][c]||sx<0||sx>=cols_||sy<4||sy>=rows_-3)continue;
      const auto &under=buffer_[sy][sx];
      if(under.color==Color::Hazard||under.color==Color::Solid)continue;
      if(under.color==Color::Player)continue;
      bool pane=r==1;
      put(sy,sx,{pane&&c==1&&!active?"□":parts[r][c],Color::Text,false,false,0,
        pane?fire:active?d.accent:metal,r==3?0u:pane&&active?0x814722u:0x1b2b35u});
    }
  }
  void valve_art(double x,double y,bool open) {
    prop_art(x,y,{" ╭┼╮ ",open?"═╡╋╞═":"═╡⊗╞═"," ╰┼╯ "},open?0xc7dfc9:iceberg::Districts[size_t(grid_.district)].accent);
  }
  void sign_art(double x,double y,int id,uint32_t color) {
    if(id==iceberg::CrownShaftPlate) {
      prop_art(x,y,{"╔═══╗","║•↑•║","╚═╤═╝","  ╵  "},0xb5cbd8);
      return;
    }
    if(id==iceberg::ArchiveTrolleyNotice) {
      prop_art(x,y,{"╔═══╗","║ ↗ ║","╚═╤═╝","  ╵  "},0xaee1df);
      return;
    }
    if(id==iceberg::ArchiveDryingLetter) {
      prop_art(x,y,{"┌────┐","│╲  ╱│","└─╳──┘","  ╵   "},0xf2d0a4);
      return;
    }
    if(id==iceberg::IrrigationCallBox) {
      prop_art(x,y,{"◀╗ "," ╚╗","  ║"," ═╩"},0xd4bc88);
      return;
    }
    if(id>=10&&id!=30){prop_art(x,y,{"╭──╮","│≋≋│","│≋ │","╰──╯"},color);return;}
    const char *face=id==30?"│JP2│":id==0?"│A D│":id==1?"│ X │":id==2?"│↑ X│":id==3?"│ ⇧ │":id==4?"│♨ !│":"│ ↑ │";
    if(id==2&&grid_.template_id==601)face="│≈ →│";
    prop_art(x,y,{"╭───╮",face,"╰─┬─╯","  │  "," ╱┴╲ "},color);
  }
  void task_art(const Interaction &node,bool done) {
    const auto &d=iceberg::Districts[size_t(grid_.district)];double x=node.area.x+node.area.w*.5,y=node.area.bottom();
    uint32_t color=done?d.stone:d.accent;
    switch(node.id) {
    case 0:prop_art(x,y,{" ╭▥╮ ","╭┴─┴╮","│╲ ╱│","╰───╯"},color);break;
    case 1:valve_art(x,y,done);break;
    case 2:{
      const auto &v=state_.adventure;
      bool warming=done&&v.machinery_kind==1&&v.machinery_left>.35&&std::abs(v.machinery_x-x)<2;
      bool lit=done&&(!warming||int(v.presentation_time*12)%2);
      prop_art(x,y,{"╭─╮",lit?"│○│":"│●│",lit?"│●│":"│○│","╰┬╯"," │ "},warming?0xe4ad68:lit?0xb8dfb7:color);break;
    }
    case 3:prop_art(x,y,{"╔═══╗","║ "+std::to_string(11+node.detail%3)+"║","╚═╤═╝"},color);break;
    case 4:prop_art(x,y,{"┌┄┐ ","│≋└┐","│≋≋│","└──┘"},color);break;
    case 5:prop_art(x,y,{" ╭╮ ","╭┤├╮","│❧ │","╰──╯"},color);break;
    case 7:prop_art(x,y,{"╭──╮","│▦▦│","│▦▦│",done?"│ ●│":"│ ○│","╰──╯"},color);break;
    default:prop_art(x,y,{"╭──╮","│╳ │","╰──╯"},color);break;
    }
  }
