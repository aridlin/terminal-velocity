// Fixed geometry only. Moving gates and growing bridges have their own art.
// Every support is drawn behind collision, actors and route markers.
  bool scenery_space(int x,int y) const {
    if(x<0||x>=cols_||y<4||y>=rows_-3)return false;
    const auto &cell=buffer_[y][x];
    return (cell.color==Color::Decor||cell.color==Color::Default)&&
      cell.background!=water_surface_background&&cell.background!=water_depth_background;
  }
  void structure_cell(int x,int y,const char *mark,uint32_t ink,uint32_t backing=0) {
    if(scenery_space(x,y))
      put(y,x,{mark,Color::Decor,false,false,0,ink,backing});
  }
  // Wider landings cap riveted boiler drums. Slender service ledges keep
  // open lattice below them, so the two silhouettes read at a distance.
  void draw_boiler_drum(int left,int right,int beam,int anchor) {
    const int mid=(left+right)/2;
    const int half=std::min(16,(right-left)/2-2);
    const int dial=mid+half/3;
    const int heat=int(state_.adventure.presentation_time*3.+anchor)%6;
    for(int y=std::max(4,beam+1);y<rows_-3;++y) {
      const int d=y-beam;
      const int radius=half-std::max(0,4-d);
      const bool seam=d==4||d%10==3;
      for(int x=std::max(0,mid-radius);x<=mid+radius&&x<cols_;++x) {
        const int offset=x-mid;
        const bool rim=std::abs(offset)==radius;
        const uint32_t metal=offset<-radius*.65?0x3e2b2c:offset>radius*.6?0x2a2026:
                             offset<0?0x563732:0x492f2f;
        const char *part=seam?(rim?"╫":(offset+radius)%5?"─":"▪"):rim?"│":" ";
        structure_cell(x,y,part,rim?0x895543:0x765040,seam?0x382629:metal);
      }
      if(d<5||half<8)continue;
      structure_cell(mid-half+3,y,d%5==1?"╪":"║",0x9d6751,0x443131);
      if(d>5&&d<12) {
        structure_cell(mid-half+5,y,d<=7?"▪":"▐",d+heat/3>7?0xdd8445:0x80594a,0x38262a);
        structure_cell(mid-half+6,y,"│",0x946451,0x38262a);
      }
      if(d>=6&&d<=8) {
        static constexpr const char *dial_face[3][5]={{"╭","─","─","─","╮"},{"│"," "," "," ","│"},{"╰","─","┬","─","╯"}};
        for(int i=-2;i<=2;++i) {
          const bool needle=d==7&&i==0;
          structure_cell(dial+i,y,needle?(heat==0?"│":"╱"):dial_face[d-6][i+2],
                         needle?0xf8bd75:0x996953,0x2c2124);
        }
      }
      if(d>=9)structure_cell(dial,y,d%6==0?"╪":"│",0x986557,0x432e2c);
    }
  }

  void draw_bookcase(int left,int right,int beam,int anchor) {
    constexpr uint32_t spines[]{0x79564b,0x4b6164,0x5e4955,0x485c71,0x796142,0x354c56};
    const int span=right-left;
    const int bays=std::max(1,span/13);
    for(int y=std::max(4,beam+1);y<rows_-3;++y) {
      const int level=y-beam;
      for(int x=std::max(0,left+1);x<right-1&&x<cols_;++x) {
        const int u=x-left-1;
        const int bay=u*bays/(span-2);
        const int start=bay*(span-2)/bays;
        const int slot=u-start;
        const int key=(slot*29+anchor*7+(level/4)*11+bay*5)%41;
        const bool edge=slot<=1||u==span-3;
        if(edge||level%4==0) {
          structure_cell(x,y,edge?level%4==0?"╬":"║":"▀",0x536573,0x273440);
        } else if(key%9==0||(level%4==1&&key%3==0)) {
          structure_cell(x,y," ",0x283441,0x182634);
        } else {
          const uint32_t ink=spines[key%6];
          structure_cell(x,y,level%4==2&&key%4==0?"▪":"▌",level%4==2&&key%4==0?0xab885b:ink,0x233141);
        }
      }
    }
  }

  void draw_walkway_supports() {
    const int district=grid_.district;
    const auto &palette=iceberg::Districts[size_t(district)];
    const uint32_t base=iceberg_base_background();
    const uint32_t face=blend_light(base,palette.stone,.60);
    const uint32_t shade=blend_light(base,palette.stone,.28);
    const uint32_t rim=blend_light(base,palette.stone,.91);
    const double row=aspect_*scale_;
    const int x0=std::max(0,int(state_.camera_x)-1);
    const int x1=std::min(grid_.width(),int(state_.camera_x+cols_*scale_)+2);
    // Find the underside of each uninterrupted horizontal span. Walk off
    // screen to its real ends so posts never slide when the camera moves.
    for(int y=1;y<grid_.height()&&y<state_.camera_y+play_rows_*row;++y) {
      auto bottom=[&](int x){
        return grid_.masonry_at(x,y-1)&&!grid_.masonry_at(x,y);
      };
      for(int x=x0;x<x1;) {
        if(!bottom(x)){++x;continue;}
        int start=x;
        while(start>0&&bottom(start-1))--start;
        while(x<grid_.width()&&bottom(x))++x;
        if(x-start<3)continue;
        // The channel under the cargo arm must stay clear for the ferry.
        if(grid_.template_id==601&&((y==32&&start==95)||(y==34&&start==85)))continue;
        int left=screen(start,y).first,right=screen(x,y).first;
        const int beam=4+int(std::ceil((y-state_.camera_y)/row-.125));
        const int span=right-left;
        if(span<6)continue;
        const int bays=std::max(1,(span+12)/23);
        for(int i=left;i<right;++i)
          structure_cell(i,beam,(i-left)%7==2?"▪":"▀",face);
        if(district==3&&grid_.room_role==iceberg::RoomRole::Traverse&&x-start>=5&&
           span>=10&&y>=3&&grid_.masonry_at(start,y-2)) {
          draw_bookcase(left,right,beam,start);
          continue;
        }
        if(district==1&&grid_.room_role==iceberg::RoomRole::Traverse&&x-start>=8&&y>=3&&
           grid_.masonry_at(start,y-2)) {
          draw_boiler_drum(left,right,beam,start);
          continue;
        }
        for(int bay=0;bay<=bays;++bay) {
          const int cx=left+2+(span-6)*bay/bays;
          if(cx<-6||cx>=cols_+6)continue;
          const double anchor=state_.camera_x+(cx+.5)*scale_;
          bool over_water=false;
          for(const auto &water:grid_.water_basins)
            if(anchor>=water.left()&&anchor<water.right()&&y<water.top())over_water=true;
          if(over_water) {
            for(int sy=4;sy<beam&&sy<rows_-3;++sy)
              structure_cell(cx,sy,sy%7==0?"╪":"│",rim);
            continue;
          }
          for(int sy=std::max(4,beam+1);sy<rows_-3;++sy) {
            const int d=sy-beam;
            if(district==4) {
              // Roots divide and descend into a darker stratum.
              const int root=cx+int(1.6*std::sin(.36*d+start+bay*2.));
              structure_cell(root,sy,d%4==0?"╲":"║",rim,shade);
              structure_cell(root+1,sy,d%5==1?"╱":"│",face,shade);
              if(d%7==2)structure_cell(root-1,sy,"◒",0x507658);
            } else if(district==3) {
              structure_cell(cx-1,sy,d%7==0?"╞":"│",face,shade);
              structure_cell(cx,sy,d%7==0?"═":" ",face,shade);
              structure_cell(cx+1,sy,d%7==0?"╡":"│",rim,shade);
            } else {
              const bool band=d%6==1;
              structure_cell(cx-1,sy,band?"╞":"▐",face,shade);
              structure_cell(cx,sy,band?"═":district==1?"║":d%2?"╱":"╲",rim,shade);
              structure_cell(cx+1,sy,band?"╡":"▌",face,shade);
            }
            if(d<=4)for(int side:{-1,1}) {
              const int brace=cx+side*(6-d);
              if(brace>=left&&brace<right)structure_cell(brace,sy,side<0?"╲":"╱",rim);
            }
          }
        }
      }
    }
  }

  void draw_deck_rigging(const MovingPlatform &platform,const Rect &deck) {
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    const auto [left,y]=screen(deck.x,deck.y);
    const int right=screen(deck.right(),deck.y).first-1;
    const auto steel=blend_light(iceberg_base_background(),d.stone,.88);
    if(platform.dy!=0.) {
      // The guide rails cover the full travel of the cage.
      const int top=screen(0,platform.base.y-std::abs(platform.dy)).second-3;
      const int low=screen(0,platform.base.y+std::abs(platform.dy)).second+2;
      for(int x:{left+1,right-1}) {
        for(int sy=std::max(4,top);sy<=std::min(low,rows_-4);++sy)
          structure_cell(x,sy,sy==top||sy==low?"╪":"║",steel);
        structure_cell(x,y-1,"▣",d.light);
        structure_cell(x,y+1,"╨",d.stone);
        for(int sy=std::max(4,low+1);sy<rows_-3;++sy)
          structure_cell(x,sy,"│",steel);
      }
      for(int x=left+2;x<right-1;++x)structure_cell(x,top,"─",steel);
    } else if(platform.dx!=0.) {
      const int a=screen(platform.base.x-std::abs(platform.dx),0).first;
      const int b=screen(platform.base.right()+std::abs(platform.dx),0).first;
      for(int x=std::max(0,a);x<std::min(cols_,b);++x)
        structure_cell(x,y+2,(x-a)%6==0?"┼":"─",steel);
      for(int x:{a,b-1})for(int sy=std::max(4,y+2);sy<rows_-3;++sy)
        structure_cell(x,sy,"║",steel);
    }
    for(int x=left;x<=right;++x)
      structure_cell(x,y+1,x==left?"╲":x==right?"╱":(x-left)%5==2?"▥":"━",d.stone);
  }

  void draw_district_materials() {
    // Shade the collision mass, never its dotted top edge or hazards.
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    const double row=aspect_*scale_;
    const uint32_t base=iceberg_base_background();
    const auto shadow=blend_light(base,d.stone,.49);
    const auto inset=blend_light(base,d.stone,.67);
    const auto highlight=blend_light(d.stone,d.light,.18);
    for(int sy=4;sy<rows_-3;++sy) {
      const double wy=state_.camera_y+(sy-4+.5)*row;
      const int tile=int(std::floor(wy)),y=int(std::floor(wy/row));
      for(int sx=0;sx<cols_;++sx) {
        auto &cell=buffer_[sy][sx];
        if(cell.color!=Color::Solid||cell.glyph!="█")continue;
        const double wx=state_.camera_x+(sx+.5)*scale_;
        const int col=int(std::floor(wx)),x=int(std::floor(wx/scale_));
        if(!grid_.masonry_at(col,tile))continue;
        bool top=!grid_.masonry_at(col,tile-1);
        bool foot=!grid_.masonry_at(col,tile+1);
        uint32_t bg=top?d.stone:foot?inset:blend_light(d.stone,base,.12);
        const char *mark=" ";
        uint32_t fg=inset;
        if(top){
          mark=x%9==2?"▪":"▀";fg=x%9==2?inset:highlight;
        } else if(foot){
          mark=x%7==3?"▪":"▄";fg=shadow;
        } else if(grid_.district==4) {
          if((x+3*y)%19==0){mark="╲";fg=shadow;}
          else if((x+7*y)%31==0){mark="▪";fg=highlight;}
        } else if(grid_.district==5) {
          if((x+2*y)%13==0){mark="╱";fg=highlight;}
          else if((x+2*y)%13==1)bg=d.stone;
        } else {
          const int seam=(x+(y/4%2)*7)%16;
          if(y%4==0)mark=seam==0?"┼":"─";
          else if(seam==0)mark="│";
          else if(y%4==1&&seam==1){mark="▪";fg=shadow;}
        }
        cell={mark,Color::Solid,false,false,0,fg,bg};
      }
    }
  }

  void draw_coil_spring(const SpringPad &spring,size_t index) {
    const auto [left,y]=screen(spring.x,spring.y-.01);
    const int width=std::max(3,screen(spring.right(),spring.y).first-left);
    const double age=state_.elapsed-state_.last_spring_time;
    const bool active=state_.last_spring==int(index)&&age>=0&&age<.24;
    const bool compressed=active&&age<.07;
    const auto &d=iceberg::Districts[size_t(grid_.district)];
    if(y<4||y>=rows_-3)return;
    for(int i=0;i<width;++i) {
      const bool end=i==0||i==width-1;
      const int x=left+i;
      if(x<0||x>=cols_||buffer_[y][x].color==Color::Hazard)continue;
      if(buffer_[y][x].color!=Color::Player)
        put(y,x,{end?(i?"╯":"╰"):"═",Color::Text,false,false,0,d.accent,0x43333a});
      if(y>4)put(y-1,x,{compressed?"━":i%2?"╲":"╱",Color::Text,false,false,0,
                          active?0xffefb7u:0xe6bf74u});
      if(active&&!compressed&&!end)structure_cell(x,y-2,"˙",0xffd18c);
    }
  }

  void draw_vent_feed(const PulseHazard &vent) {
    const auto [x,y]=screen(vent.area.x+vent.area.w*.5,vent.area.bottom());
    if(x<-1||x>=cols_+1)return;
    const int end=rows_-3;
    for(int sy=std::max(4,y);sy<end;++sy) {
      if(sy>y+1&&x>=0&&x<cols_&&buffer_[sy][x].rim)break;
      const bool clamp_ring=(sy-y)%4==2;
      for(int i=-1;i<=1;++i) {
        if(x+i<0||x+i>=cols_)continue;
        auto &cell=buffer_[sy][x+i];
        if(cell.color!=Color::Solid&&!scenery_space(x+i,sy))continue;
        const uint32_t metal=vent.active(state_.elapsed)?0xdf8a58:0x92573e;
        put(sy,x+i,{clamp_ring?"═":i==0?"║":"│",Color::Decor,false,false,0,
                    clamp_ring?0xbd9161u:metal,0x482c29});
      }
    }
  }

  void back_facade(double x,double feet,int width,int height,uint32_t color) {
    auto [left,bottom]=screen(x,feet);
    for(int y=std::max(4,bottom-height);y<std::min(rows_-3,bottom);++y)
      for(int col=std::max(0,left);col<std::min(cols_,left+width);++col) {
        auto &cell=buffer_[y][col];
        if(cell.color==Color::Decor||cell.color==Color::Default)
          cell={" ",Color::Decor,false,false,0,0,color};
      }
  }
