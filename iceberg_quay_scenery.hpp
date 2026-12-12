// RenderGrid members. The far wall and housing move more slowly than the
// quay. All decoration sits behind collision, the courier and route signals.
  void draw_quay_depth() {
    if(grid_.district!=0||grid_.room_role==iceberg::RoomRole::Secret)return;
    const double clock=state_.adventure.presentation_time;
    const double row=aspect_*scale_;
    const double quay=grid_.spawn_y+kPlayerHeight;
    const bool dawn=grid_.template_id==330;
    const int far_x=int(std::floor(state_.camera_x*.24/scale_));
    const int near_x=int(std::floor(state_.camera_x*.56/scale_));
    const int horizon=4+int(std::floor((12.8+(quay-16.8-state_.camera_y)*.52)/row));
    constexpr int roofs[]={6,9,7,5,11,8,7,10,5,8,6,9};
    constexpr int peaks[]={12,10,9,15,12,8,10,13,11,14,9,10};
    for(int y=4;y<rows_-3;++y)for(int x=0;x<cols_;++x) {
      auto &cell=buffer_[y][x];
      if(cell.color==Color::Solid&&(cell.glyph=="▓"||cell.glyph=="▥")) {
        // Masonry details are inset into the wall, never black cutouts.
        cell.background=iceberg::Districts[0].stone;
        cell.rgb=0x284958;
      }
      if(cell.color!=Color::Default&&cell.color!=Color::Decor)continue;
      if(cell.background==water_surface_background||cell.background==water_depth_background)continue;
      const int altitude=horizon-y;
      const int wall_x=far_x+x+4,housing_x=near_x+x+9;
      const int tower=wall_x/12,face=wall_x%12,house=housing_x/15,col=housing_x%15;
      const int roof=roofs[house%12],peak=peaks[tower%12];
      // The blue open space is brightest just over the distant rooftops.
      const double fog=clamp((20.-altitude)/14.,0.,1.);
      uint32_t bg=blend_light(0x0b1621,0x244556,fog);
      if(dawn)bg=blend_light(0x405e78,0xffbc8a,fog);
      uint32_t fg=0x345567;
      const char *mark=" ";
      if(altitude<peak&&face<11) {
        bg=face<8?0x182e3d:0x142737;
        if(dawn)bg=blend_light(bg,face<8?0x98675d:0x6f5870,.68);
        if(altitude==peak-1){mark="▀";fg=0x294654;}
        else if(face==2||face==5) {
          if((peak-altitude)%3==0&&(tower+altitude+face)%4!=0) {
            mark="▪";fg=(tower+face)%3==0?0x806a51:0x416374;
          }
        }
      } else if(altitude>=peak&&altitude<peak+3&&face==4&&tower%3==1) {
        mark=altitude==peak+2?"╥":"║";fg=0x1a3242;
      }
      if(altitude<=roof&&col!=14) {
        bg=col<10?0x10232f:0x0d1e2b;
        if(dawn)bg=col<10?0x364252:0x293443;
        fg=dawn?0x665c62:0x2a4350;
        if(altitude==roof)mark=col==0?"╭":col==13?"╮":"─";
        else if(col==0||col==10)mark="│";
        else if((roof-altitude)%3==2&&col>=2&&col<=8&&col%3!=1) {
          // A few flats wake up at a time, in a repeatable pattern.
          const int unit=house*17+(roof-altitude)*5+col/3;
          const double phase=std::fmod(clock+unit*7.7,31.);
          bool lit=((state_.adventure.story&(uint64_t(1)<<18))&&unit%3==0)||unit%5==1||(unit%4==0&&phase<16.);
          mark=col%3==2?"▐":"▌";
          fg=lit?(unit%2?0xa5805c:0x947458):0x27404b;
          if(lit)bg=0x393133;
        }
      }
      if(altitude==roof+1&&col>7&&col<10&&house%2==1){mark="▄";fg=0x14222a;}
      // Preserve the checkpoint lamp's pool of light.
      double wx=state_.camera_x+x*scale_,wy=state_.camera_y+(y-4)*row;
      if(grid_.template_id==600&&wy>40.&&wx<16.) {
        double dx=wx-6.,dy=wy-45.5;
        bg=blend_light(bg,0x573a28,.55*clamp(1.-(dx*dx+dy*dy)/24.,0.,1.));
      }
      cell={mark,Color::Decor,false,false,0,fg,bg};
    }
  }

  void draw_post_office() {
    auto [left,feet]=screen(3,grid_.template_id==330?49.:48.);
    const int top=feet-9;
    constexpr uint32_t trim=0x578492,brass=0xc89960;
    const std::string sign=tr("P O C Z T A","P O S T");
    const int start=(30-int(sign.size()))/2;
    for(int y=0;y<9;++y)for(int x=1;x<=30;++x) {
      const int sy=top+y,sx=left+x;
      if(sy<4||sy>=rows_-3||sx<0||sx>=cols_)continue;
      const auto &old=buffer_[sy][sx];
      if(old.color!=Color::Decor&&old.color!=Color::Default)continue;
      if(y==0&&(x<5||x>26))continue;
      uint32_t bg=0x192f3b,fg=trim;
      std::string glyph=" ";
      if(y==0) {
        glyph=x==5?"╱":x==26?"╲":"─";fg=0x75a0a9;bg=0x1c3744;
      } else if(y==1||y==3) {
        glyph=x==1?(y==1?"╔":"╟"):x==30?(y==1?"╗":"╢"):y==1?"═":"─";
      } else if(x==1||x==30)glyph="║";
      else if(y==2) {
        bg=0x26373e;
        if(x>=start&&x<start+int(sign.size())){glyph=sign[x-start];fg=0xf5cc81;}
        if(x==4||x==27){glyph="▪";fg=brass;}
      } else if(x>=16&&x<=22) {
        bg=0x111f2a;
        if(y==4)glyph=x==16?"╭":x==22?"╮":"─";
        else if(x==16||x==22)glyph="│";
        else if(y==5){glyph="▀";fg=0xc5935b;bg=0x533d33;}
        else if(y==7&&x==21){glyph="•";fg=brass;}
      } else if(y==4||y==5) {
        if((x>=3&&x<=13)||(x>=24&&x<=28)) {
          if(x%3==2){glyph="│";fg=0x604633;bg=0x503a2e;}
          else {glyph=y==4?"▄":"▀";fg=0xd49d60;bg=0x764f34;}
        }
      } else if(y==6||y==8){glyph="─";fg=0x3e5861;}
      put(sy,sx,{glyph,Color::Decor,false,false,0,fg,bg});
    }
  }

  // On the maintenance routes the platforms are scaffolding around a
  // stationary ship. Its keel rests on blocks and its bridge spans several
  // jumps. Keep this layer behind every playable surface.
  void draw_shipyard() {
    const int id=grid_.template_id;
    if(id!=4&&id!=400&&id!=401&&id!=402&&id!=403&&id!=508)return;
    const double row=aspect_*scale_;
    const double time=state_.adventure.presentation_time;
    if(id==401) {
      // The powered shuttles travel above the tide. This distant water
      // follows the rising bank and stays below all three crossings.
      int origin=int(state_.camera_x*.65/scale_);
      for(int x=0;x<cols_;++x) {
        const int wx=origin+x;
        const double tide=55.-.055*(state_.camera_x+x*scale_);
        const int line=screen(0,tide).second;
        for(int y=std::max(4,line);y<rows_-3;++y) {
          const int depth=y-line;
          const bool gold=(wx+int(2*std::sin(time*2.+depth*2.7)))%31<4;
          const bool glint=(wx+int(time*3.)+depth*7)%21<4;
          structure_cell(x,y,gold?"╴":glint?"∼":depth?" ":"─",gold?0x946b49:0x427080,
            blend_light(0x1f4757,0x0e2031,clamp(depth/9.,0.,1.)));
        }
      }
      return;
    }
    const int center=cols_/2+int(std::floor((grid_.width()*.5-state_.camera_x-cols_*scale_*.5)*.64/scale_));
    auto vessel=[&](int amidships,int h,double keel,bool reverse) {
      const int base=4+int(std::floor((keel-state_.camera_y)/row));
      int dir=reverse?-1:1;
      for(int x=0;x<cols_;++x) {
        const int u=(x-amidships)*dir;
        if(std::abs(u)>h)continue;
        int offset=u+h;
        for(int y=4;y<rows_-3;++y) {
          if(!scenery_space(x,y))continue;
          int z=base-y;
          const char *mark=" ";
          uint32_t ink=0x304756,wall=0x182b39;
          if(z<0) {
            if(std::abs(u)>h-17||offset%21>6)continue;
            wall=0x1e2d38;
            mark=z==-1?"▀":offset%21==0?"▐":offset%21==6?"▌":z%3?" ":"─";
            ink=z==-1?0x695047:0x364554;
          } else if(z<10) {
            const int trim=u<0?std::max(0,6-z):std::max(0,16-z*2);
            if(std::abs(u)>h-trim)continue;
            if(std::abs(u)==h-trim) {
              mark=u<0?"╲":"╱";ink=0x53646b;
            } else if(z==9) {
              mark="▀";ink=0x69767a;wall=0x344651;
            } else if(z==7&&offset%6==2) {
              mark="◉";ink=offset%5==1?0xb78c60:0x547080;
              wall=0x142530;
            } else if(z==4) {
              mark="▄";ink=0x723e37;wall=0x344651;
            } else {
              wall=z<4?0x472d30:0x1c3140;
              ink=z<4?0x63393a:0x324855;
              int seam=(offset+(z/3%2)*6)%14;
              mark=z%3==0?"─":seam==0?"│":seam==1?"▪":" ";
            }
          } else if(u>=-h/2&&u<h/2&&z<=14) {
            wall=0x344954;ink=0x53616a;
            if(z==14){mark="▀";ink=0x6a7678;}
            else if(z==12||z==13) {
              const int bay=offset/5;
              if(offset%5<3) {
                const bool lit=bay%3!=1;
                wall=lit?0x684934:0x122632;
                ink=lit?0xc4905c:0x243b49;
                mark=z==13?"▄":"▀";
              }
            } else if(z==10)mark="─";
          } else if(z<=11) {
            if(z==10&&offset%5)continue;
            mark=z==11?(offset%5?"─":"┬"):"│";ink=0x536673;
          } else if(std::abs(u+h/5)<=4&&z<21) {
            wall=z==18||z==17?0x844b3a:0x21323e;
            if(z==20){mark="▀";ink=0x4c5c61;}
          } else if(u==h/3&&z<=24) {
            mark=z==24?"▪":z==21?"┼":"│";
            ink=z==24?0xd08960:0x51606b;
          } else if(std::abs(u-h/3)<6&&z==21) {
            mark="─";ink=0x586371;
          } else continue;
          structure_cell(x,y,mark,ink,wall);
        }
      }
    };
    if(id==403) {
      vessel(center-76,69,50.,false);
      vessel(center+76,69,48.,true);
    } else vessel(center,id==508?114:84,id==400?49.:id==402?48.:id==508?45.:41.,false);
  }

  void draw_ferry_channel() {
    const bool garden=grid_.template_id==50;
    if((grid_.district!=0&&!garden)||grid_.water_basins.empty())return;
    const double row=aspect_*scale_;
    const double time=state_.adventure.presentation_time;
    for(size_t i=0;i<grid_.water_basins.size();++i) {
      const auto &water=grid_.water_basins[i];
      const auto [left,line]=screen(water.x,water.y+.5*row);
      const int right=screen(water.right(),water.y).first;
      if(right<-62||left>cols_+62)continue;
      int reach_left=left-60,reach_right=right+60;
      if(grid_.water_basins.size()>1) {
        if(i>0)reach_left=screen((water.left()+grid_.water_basins[i-1].right())*.5,0).first;
        if(i+1<grid_.water_basins.size())
          reach_right=screen((water.right()+grid_.water_basins[i+1].left())*.5,0).first;
      }
      // The ferry crosses the foreground channel. A more distant waterline,
      // pilings and broken vertical reflections carry on behind both piers.
      for(int y=std::max(4,line-4);y<rows_-3;++y) {
        const int depth=y-line;
        for(int x=std::max(0,reach_left);x<std::min(cols_,reach_right);++x) {
          auto &cell=buffer_[y][x];
          const int u=x-left+18;
          const int ripple=int(std::floor(1.6*std::sin(time*2.+depth*2.7)));
          const bool gold=(u+ripple+48)%33<3;
          const bool glint=(u+int(time*3)+depth*7+90)%23<3;
          if((depth<0||x<left||x>=right)&&scenery_space(x,y)) {
            const uint32_t bg=blend_light(garden?0x15312d:0x102c3b,
                                         garden?0x1d4947:0x214659,clamp((depth+4.)/4.,0.,1.));
            const char *wave=gold?"╴":glint?"∼":depth==-4?"─":" ";
            const int extent=std::min(x-reach_left,reach_right-1-x);
            const double fade=clamp(extent/14.,0.,1.);
            if(fade>=.95)structure_cell(x,y,wave,gold?0x916e47:0x35596b,bg);
            else cell.background=blend_light(cell.background,bg,fade);
          } else if(depth>0&&cell.background==water_depth_background&&(glint||gold)) {
            cell.glyph=(depth+u)%3?"╴":"─";
            cell.rgb=gold?0x736047:0x28586e;
          }
        }
      }
      for(int side:{-1,1}) {
        int post=side<0?left-1:right;
        if(garden) {
          // Reeds line the irrigation terraces. Their roots descend through
          // the bank rather than through the passing leaf.
          for(int clump=0;clump<4;++clump) {
            int stem=post+side*(clump*2+2);
            int length=4+(clump*5+int(i))%4;
            int sway=int(std::round(std::sin(time*.8+clump)*.67));
            for(int j=0;j<length;++j)structure_cell(stem,line-j,"│",0x597346);
            structure_cell(stem+sway,line-length,sway>0?"╱":sway<0?"╲":"╷",0xb5995d);
            structure_cell(stem+side,line-3,side<0?"╲":"╱",0x759553);
          }
          continue;
        }
        // Tie each cap to its quay wall. Dark rubber fenders face the boat.
        for(int y=std::max(4,line-10);y<rows_-3;++y) {
          if(y<line-5&& !grid_.solid_at(int(side<0?water.x-1:water.right()),
             int(state_.camera_y+(y-4)*row)))continue;
          structure_cell(post,y,(y-line)%4==0?"═":"║",0x557683,0x233d48);
          structure_cell(post+side,y,(y-line)%4==0?"╪":"│",0x456473,0x1c3442);
        }
        for(int i=1;i<=4;++i)
          structure_cell(post+side*(i+1),line+i-3,side<0?"╱":"╲",0x506f74);
      }
    }
    if(grid_.template_id==601) {
      // The high detour is the service arm of the dock crane. Its upright
      // continues down behind the signal to the exact bank below.
      const auto [mast,head]=screen(91.8,29);
      const int floor=screen(91.8,49).second;
      const int boom=screen(107,30).first;
      for(int y=std::max(4,head);y<floor&&y<rows_-3;++y) {
        structure_cell(mast-2,y,"║",0x577580);
        structure_cell(mast-1,y,(y-head)%2?"╱":"╲",0x486570);
        structure_cell(mast,y,"║",0x577580);
      }
      for(int x=mast;x<boom;++x) {
        structure_cell(x,head-1,(x-mast)%4?"─":"╥",0x729198);
        structure_cell(x,head,(x-mast)%2?"╱":"╲",0x446876);
      }
      const int jib=screen(0,32).second;
      for(int y=std::max(4,head+1);y<jib&&y<rows_-3;++y)
        for(int x:{mast+9,boom-3})structure_cell(x,y,"║",0x748e98);
      for(int step=0;step<9;++step) {
        structure_cell(mast+step,jib+8-step,"╱",0x587a83);
        structure_cell(mast+step+1,jib+8-step,"╱",0x334f60);
      }
      // The landing is cantilevered off the west side of the mast.
      const int bracket=screen(85,34).second;
      for(int j=0;j<6;++j) {
        structure_cell(mast-3-j,bracket+5-j,"╲",0x6a8a91);
        structure_cell(mast-4-j,bracket+5-j,"╲",0x3c5962);
      }
    }
  }
  void draw_quay_transit() {
    if(grid_.template_id!=600&&grid_.template_id!=330)return;
    const auto &view=state_.adventure;
    const bool restored=grid_.template_id==330||(view.story&(uint64_t(1)<<16));
    const int origin=int(state_.camera_x*.56/scale_);
    const int rail=screen(0,37.).second;
    if(rail<4||rail-6>=rows_-3)return;
    // The line reaches the district before the first rescue. The signal
    // and cars wake up only after the courier brings Bogdan home.
    for(int x=0;x<cols_;++x) {
      const int u=x+origin;
      structure_cell(x,rail-6,u%39==4?"┬":"─",0x334955);
      structure_cell(x,rail,"▀",0x405964,0x1e3442);
      if(u%39==4) {
        for(int y=std::max(4,rail-5);y<rows_-3;++y)
          structure_cell(x,y,y==rail?"╬":"║",0x314955,0x1c313d);
        structure_cell(x+1,rail-3,"▪",restored?0x87b794:0x9c5946,0x192a34);
        for(int i=1;i<=4;++i)for(int side:{-1,1})
          structure_cell(x+side*(5-i),rail+i,side<0?"╲":"╱",0x354e5b);
      }
    }
    if(!restored)return;
    const int line=int(grid_.width()*.56/scale_)+cols_+68;
    const int nose=int(std::fmod(view.presentation_time*12.+46.,double(line)))-origin;
    for(int car=0;car<2;++car) {
      int start=nose-car*25-23;
      for(int i=0;i<24;++i) {
        int x=start+i;
        if(x<0||x>=cols_)continue;
        if(i==9||i==10)structure_cell(x,rail-5,i==9?"╱":"╲",0x4b6067);
        structure_cell(x,rail-4,"▄",0x626664);
        bool frame=i%4==0||i==23;
        structure_cell(x,rail-3,frame?"│":i%5==2?"▄":"▀",frame?0x384651:0xc19660,frame?0x4a5a61:0x76513a);
        structure_cell(x,rail-2,i==23&&!car?"▪":"▀",i==23&&!car?0xfad495:0x995842,0x613b35);
        if(i>=2&&i<=21)structure_cell(x,rail-1,i==3||i==20?"◉":"▀",i==3||i==20?0x718189:0x1b2b35,0x14232e);
      }
      if(car)structure_cell(start+24,rail-2,"─",0x55646b);
    }
  }
  // Freight trolley above the lesson ferry. The track is fixed to the
  // crane, the fall lines move with the trolley, and the deck is exactly
  // the top of the crate carried by world_step.
  void draw_freight_trolley(const MovingPlatform &lift,const Rect &deck) {
    const auto [left,floor]=screen(deck.x,deck.y);
    const int right=screen(deck.right()-.001,deck.y).first;
    const int axle=(left+right)/2;
    const bool warehouse=grid_.template_id==19;
    const double tower=warehouse?lift.base.x-5.:91.8;
    const auto [mast,beam]=screen(tower,warehouse?22.:21.);
    const int end=screen(warehouse?tower+15.:lift.base.right()+lift.dx,0.).first+(warehouse?0:2);
    const int landing=screen(0,warehouse?lift.base.y+2.5:29.).second;
    const bool waiting=lift.stop(state_.elapsed)!=0;
    const uint32_t steel=warehouse?0x926a53:0x5c808c,iron=warehouse?0x493333:0x2d4d5b;
    const uint32_t lattice=warehouse?0x725046:0x416676;
    constexpr uint32_t wood=0x975e3c,band=0xd3965d,cleat=0x563d33;
    uint32_t lamp=waiting?0xace2ae:0xf5bd69;
    for(int y=std::max(4,beam-4);y<landing&&y<rows_-3;++y) {
      for(int i=-2;i<=1;++i) {
        const bool edge=i==-2||i==1;
        structure_cell(mast+i,y,edge?"║":(y-beam)&1?"╲":"╱",edge?steel:lattice,iron);
      }
    }
    for(int x=std::max(0,mast-(warehouse?0:12));x<=end&&x<cols_;++x) {
      const int i=x-mast;
      structure_cell(x,beam-2,"▄",warehouse?0x976e59:0x6b858c);
      structure_cell(x,beam-1,i%6==0?"║":(i/3)%2?"╲":"╱",steel,iron);
      structure_cell(x,beam,"▀",warehouse?0xac8669:0x748e93,warehouse?0x36292b:0x243e49);
      if(i<-5) {
        structure_cell(x,beam+1,"▥",0x465964,iron);
        structure_cell(x,beam+2,"▄",0x3f515d,iron);
      }
    }
    if(warehouse&&lift.base.x>55.)
      for(int y=std::max(4,beam+1);y<screen(0,30.).second&&y<rows_-3;++y) {
        structure_cell(end,y,"║",steel,iron);
        structure_cell(end-1,y,(y-beam)%2?"╲":"╱",steel,iron);
      }
    for(int i=-3;i<=3;++i) {
      structure_cell(axle+i,beam,std::abs(i)==2?"◉":"═",band,cleat);
      structure_cell(axle+i,beam+1,i==0?"▪":"▀",i==0?lamp:band,cleat);
    }
    for(int side:{-1,1}) {
      int corner=side<0?left+1:right-1;
      for(int y=std::max(4,beam+2);y<floor&&y<rows_-3;++y) {
        const int run=std::min(floor-y-1,std::abs(axle-corner)-2);
        int x=corner-side*run;
        structure_cell(x,y,run<std::abs(axle-corner)-2?(side<0?"╱":"╲"):"│",0x86a8b0);
      }
    }
    for(int x=std::max(0,left);x<cols_&&x<=right;++x) {
      bool rim=x==left||x==right;
      bool bound=x==left+2||x==right-2;
      if(floor>=4&&floor<rows_-3)
        put(floor,x,{"▔",Color::Text,false,false,0,0xffdb94,cleat});
      for(int j=1;j<=3;++j) {
        int y=floor+j;
        if(y<4||y>=rows_-3)continue;
        const char *part=rim?"║":bound?(j==1?"▪":"│"):j==3?"▄":x==axle&&j==2?"↑":"─";
        const uint32_t ink=bound?0xb3abb0:rim||j==3?cleat:band;
        put(y,x,{part,Color::Text,false,false,0,ink,bound?0x52636c:wood});
      }
      if(rim)structure_cell(x,floor-1,"▣",lamp,iron);
    }
  }

  // Carry the service line from roof to roof. Both insulators and the
  // hanging bulb follow the same projected cable, including at low zoom.
  void draw_quay_wire(double from,double floor_a,double to,double floor_b) {
    const double height=std::min(floor_a,floor_b)-6.;
    const auto [left,top]=screen(from,height);
    const int right=screen(to,height).first;
    if(right<0||left>=cols_||right-left<6)return;
    for(int x:{left,right}) {
      const int deck=screen(0,x==left?floor_a:floor_b).second;
      for(int y=std::max(4,top+1);y<deck&&y<rows_-3;++y)
        structure_cell(x,y,y==deck-1?"╨":"│",0x385460);
      structure_cell(x,top,x==left?"╒":"╕",0x647b80);
      structure_cell(x,top-1,"╥",0x647b80);
    }
    const int sag=std::clamp((right-left)/10,1,3);
    int last=top;
    for(int x=left+1;x<right;++x) {
      const double u=double(x-left)/(right-left);
      const int y=top+int(std::round(4*u*(1-u)*sag));
      const bool lamp=x==(left+right)/2;
      structure_cell(x,y,lamp?"┬":y==last?"─":y>last?"╲":"╱",0x395661);
      if(lamp) {
        structure_cell(x,y+1,"╥",0x896e51);
        structure_cell(x,y+2,"▪",0xd9a568,0x443832);
      }
      last=y;
    }
  }

  void draw_quay_launch(const SpringPad &pad,size_t index) {
    const bool canopy=pad.awning;
    const auto [left,y]=screen(pad.x,pad.y);
    const int end=screen(pad.right(),pad.y).first;
    if(left>=cols_||end<0)return;
    const int mid=(left+end)/2;
    const double age=state_.elapsed-state_.last_spring_time;
    const bool hit=state_.last_spring==int(index)&&age<.26;
    const bool flex=hit&&age<.075;
    if(canopy) {
      // The high awning cantilevers from the fishmonger's upper gallery.
      if(index==1) {
        draw_scenery_pipe({{103.,29.},{103.,31.8},{110.,31.8},{110.,42.}},0x6a6258);
      } else {
        for(int x:{left+1,end-2})for(int r=y+2;r<screen(0,48.).second;++r)
          structure_cell(x,r,"║",0x906348);
        structure_cell(left+3,y+3,"◈",0xd49d60);
        structure_cell(left+5,y+3,"◈",0xb86549);
      }
      for(int x=left;x<end;++x) {
        const bool pale=((x-left)/3)%2==0;
        const int row=y+(flex&&x>left+1&&x<end-2);
        structure_cell(x,row,x==left?"╭":x==end-1?"╮":"━",pale?0xffdda3:0xf39b6a,pale?0xad7857:0x9d4537);
        structure_cell(x,row+1,"▀",pale?0xeabd82:0xd0684c);
      }
    } else {
      const int floor=screen(0,49.).second;
      for(int r=y+1;r<floor;++r) {
        structure_cell(left+1,r,"║",0x768b94);
        structure_cell(mid,r,"╫",0x9b7758,0x433934);
        structure_cell(end-2,r,"║",0x768b94);
      }
      for(int x=left;x<end;++x)
        structure_cell(x,y+int(flex),x==left?"╞":x==end-1?"╡":(x-left)%3?"━":"›",0xc1ebbf,0x40605d);
      structure_cell(mid-1,floor-1,"▣",0xbfa574);
    }
    structure_cell(mid,y-1,"↗",hit?0xffffff:canopy?0xffd69a:0xc1ebbf);
    if(hit&&!flex)structure_cell(mid+2,y-2,"✧",0xffdfa6);
  }

  void draw_drying_posts(const Rect &line) {
    const auto [left,y]=screen(line.x,line.y);
    const int end=left+int(line.w/scale_)-1;
    // The two over-water ends are tied back to the closest roof.
    for(int x:{left,end}) {
      const bool west=x<screen(65.,0).first;
      const int foot=west?std::min(x,screen(59.,0).first):std::max(x,screen(71.,0).first);
      const int floor=screen(0,west?50.:46.).second;
      for(int r=y-1;r<floor;++r)structure_cell(foot,r,r==floor-1?"╨":"║",0x667882);
      for(int i=std::min(foot,x);i<=std::max(foot,x);++i)
        structure_cell(i,y-1,i==foot?"╥":"─",0x758993);
    }
  }
