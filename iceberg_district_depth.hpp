// Parallax layers in terminal cells. Far and near positions are quantised
// independently of gameplay so a platform always moves with its collision.
  struct Backdrop {
    const char *glyph=" ";
    uint32_t ink=0,wall=0;
  };
  Backdrop heating_works(int far_x,int near_x,int height,double clock) const {
    // Tall tapered smokestacks beyond three banks of copper accumulators.
    const int stack=far_x/24,flue=far_x%24;
    const int cap=16+(stack*13)%7;
    const int heat=std::max(0,12-std::abs(height-6));
    Backdrop c{" ",0x674335,blend_light(0x1c151d,0x623627,heat/12.)};
    if(flue>=5&&flue<=9&&height<=cap) {
      c.wall=flue==5?0x462831:0x281e27;
      if(height==cap||height==cap-3)c={"▀",0x805038,0x40252a};
      else if(height==cap-1&&flue==8)c={"▪",0xcc7548,0x442729};
      else if((cap-height)%5==0)c.glyph="┄";
    }
    const int tank=near_x/33,col=near_x%33;
    const int top=11+((tank*7+3)%6),depth=top-height;
    if(col>=4&&col<=21) {
      const int edge=std::min(col-4,21-col);
      if(depth<0&&col>=12&&col<=14) {
        c={"│",0x624333,0x362428};
        if((depth+80)%6==0)c={"═",0x79503b,0x3f2826};
      }
      if(depth>=0&&edge+depth*2>=4) {
        const double curve=std::max(0.,1.-std::abs(col-9.)/9.);
        c={" ",0x58352d,blend_light(0x231920,0x4e2e27,curve)};
        if(depth==0)c.glyph="─";
        else if(depth%7==2)c={edge==1||edge==4?"▪":"━",0x734937,0x392527};
        else if(edge==2)c.glyph="│";
        if(depth==5&&edge>4) {
          const bool lit=(int(clock*3)+col*7+tank)%7<5;
          c={"▥",lit?0xa8623du:0x855139u,0x573021};
        }
        if(depth>=9&&depth<=13&&edge>=5) {
          c={" ",0x99512c,0x1e1920};
          if(depth==9)c.glyph="─";
          else if(edge==5)c.glyph="│";
          else if(depth>=11) {
            const int fire=(col*11+int(clock*4)+tank)%5;
            c={depth==11?(fire<2?"▄":" "):"▥",0xba6237,depth==11?0x402427u:0x6a3326u};
          }
        }
      }
    }
    if(col==26||col==27||col==30) {
      c={"│",0x684035,col==27?0x392629u:0x2d1f25u};
      if((height+96)%6==0)c={"═",0x84523a,0x452a29};
    }
    if(height==3||height==4) {
      c={height==4?"▄":"▀",0x57332b,0x302025};
      if(col%9==2)c={"║",0x916345,0x3c2927};
    }
    return c;
  }

  Backdrop windowsill(int far_x,int near_x,int height,double clock) const {
    // Violet dusk behind deep-set apartment windows and enclosed walkways.
    const int tower=far_x/17,px=far_x%17,roof=11+(tower*5)%9;
    Backdrop c{" ",0x554263,blend_light(0x19172c,0x604354,clamp((22.-height)/16.,0.,1.))};
    if(height<roof&&px<15) {
      c.wall=px<10?0x30273e:0x251f36;
      if((roof-height)%3==0&&px%4==2)c={ "▪",(tower+px+height)%4==1?0xab7456u:0x544263u,c.wall};
    }
    const int wing=near_x/37,col=near_x%37;
    const int top=11+(wing*5)%6;
    if(col>=5&&col<=28&&height<=top) {
      const int floor=top-height,level=floor/5;
      const int pane=(col-5)%7;
      c.wall=col>25?0x1b182b:0x251e30;
      c.ink=0x59425a;
      if(floor%5==0)c={col==5||col==28?"╫":"─",0x634b65,0x38293e};
      else if(pane==0&&col<26)c.glyph="│";
      else if(col<26&&(floor%5==2||floor%5==3)&&pane>=2&&pane<=5) {
        int flat=wing*19+level*5+(col-5)/7;
        bool lit=flat%3==1||(flat%3==0&&std::fmod(clock+flat*11.,38.)<18.);
        c.wall=lit?0x5e443f:0x34304a;
        c.ink=lit?0xb08159:0x59516c;
        c.glyph=floor%5==2?"▄":"▀";
        if(flat%4==1&&pane==3)c={ "│",0x36233a,0x402d39};
      } else if(col>25&&floor%5==3)c={"─",0x392d45,0x241e30};
    }
    // A tram cable with a shallow sag across the lightwell.
    const int gap=col>=29?col-29:col+8;
    if((col>=29||col<5)&&height==10-(gap>=3&&gap<=9?1:0))
      c={gap==3?"╲":gap==9?"╱":"─",0x756176,c.wall};
    if((col>=29||col<5)&&(height==3||height==4)) {
      c={height==3?"─":gap%3==0?"│":" ",0x60475b,0x211c2c};
    }
    return c;
  }

  Backdrop archive_stacks(int far_x,int near_x,int height,double clock) const {
    // Tall glazed bays light the stacks. Aisles and lamps repeat on the
    // building's grid, not the camera's. Book spines stay below prop contrast.
    const int bay=(far_x+10)%38,arch=std::abs(bay-18);
    const int top=20-std::max(0,arch-4)/2;
    Backdrop c{" ",0x344c61,0x101a2b};
    if(arch<=12&&height<=top&&height>=2) {
      const int glow=std::max(0,12-arch);
      c.wall=blend_light(0x1b2b40,0x3c5a70,glow/12.);
      if(height==top)c.glyph=arch<6?"─":bay<18?"╱":"╲";
      else if(bay%6==0||height%5==0)c={bay%6==0?"│":"─",0x18283c,c.wall};
    }
    const int case_no=near_x/33,col=near_x%33;
    const int depth=14+(case_no%3)*2-height;
    if(col<19&&depth>=0) {
      c={" ",0x34415a,0x132035};
      if(col==0||col==18||col==9)c={"║",0x3e4655,0x1e2938};
      else if(depth%4==0)c={"━",0x445066,0x213148};
      else if(depth%4>=2) {
        const int file=col*17+case_no*7+depth/4;
        constexpr uint32_t spines[]={0x283e51,0x35465b,0x424357,0x3b414a,0x504550};
        if(file%7!=4)c={depth%4==2?"▄":"█",spines[file%5],c.wall};
      }
    }
    const int lamp=std::abs(col-25);
    if(lamp==0&&height>11)c={"│",0x546074,c.wall};
    if(height==11&&lamp<3)c={lamp==2?(col<25?"╱":"╲"):"▄",0x997e5a,c.wall};
    if(height==10&&lamp<=1)c={"▀",0xf3cb82,0x62503d};
    if(height<10&&height>=-3&&lamp<=(12-height)*.73) {
      double light=(10.+height)*.023*std::min(1.,(height+4.)/6.);
      c.wall=blend_light(c.wall,0x8c704a,light);
      if((far_x*17+height*7+int(clock*1.5))%103==0)c={"·",0xac9162,c.wall};
    }
    return c;
  }

  Backdrop glasshouse(int far_x,int near_x,int height,double clock) const {
    // Filtered light, canopy and trunks occupy three depths. The tall stalks
    // overlap the glass ribs without imitating climbable foreground vines.
    const int rib=far_x%36,span=std::abs(rib-18);
    const int roof=20-std::max(0,span-5)/2;
    Backdrop c{" ",0x2a5147,0x102223};
    if(height<=roof) {
      const double beam=clamp(1.-std::abs(rib-12+height/3)/12.,0.,1.);
      c.wall=blend_light(0x183834,0x506447,beam*.76);
      if(height==roof)c.glyph=span<=5?"─":rib<18?"╱":"╲";
      else if(rib%9==0||height==12)c.glyph=rib%9?"─":"│";
    }
    const int stem=near_x/29,dx=near_x%29-14;
    const int crown=9+stem*5%7,dy=crown-height;
    if(dy>=0&&std::abs(dx+(dy/6)%3-1)<2) {
      c={"│",0x27483a,0x152d2d};
      if(dy%5==0)c.glyph="╫";
    }
    for(int branch:{-1,1}) {
      const int side=dx*branch;
      const int tier=dy+(branch==1?1:0);
      if(tier<0||side<0||side>12)continue;
      int part=tier%7;
      int reach=12-std::abs(part-2)*3;
      if(part<=3&&side<reach) {
        c.wall=branch>0?0x18352c:0x1e3c31;
        c.ink=part==0?0x517041:0x375c3b;
        c.glyph=side==reach-1?(branch<0?"◢":"◣"):side%4==0?"╱":part==0?"▄":" ";
      }
      if(part==4&&side>=4&&side<8&&stem%3!=2)
        c={side%2?"●":"·",side%2?0xa56543u:0x72954cu,c.wall};
    }
    if(height<2) {
      c.wall=0x102624;
      if((near_x*3+height*5+54)%7==0)c={"╱",0x244433,c.wall};
    }
    if((near_x*37+height*13+1497)%193==0&&std::sin(clock*1.6+near_x)>.15)
      c={"·",0xcccc80,c.wall};
    return c;
  }

  Backdrop crown_sky(int far_x,int near_x,int height,double clock) const {
    // The highest district opens onto distant glacial ridges and moving bands
    // of polar light. Neither the peaks nor the snow use the bright ledge ink.
    const auto night=blend_light(0x0d152b,0x425878,clamp((22.-height)/16.,0.,1.));
    Backdrop c{" ",0x728299,night};
    const int crest=15+int(2.6*std::sin(.064*far_x+clock*.12)+1.2*std::cos(.14*far_x));
    const int halo=height-crest;
    if(halo>=0&&halo<7) {
      double opacity=(7.-halo)/7.*(.32+.20*std::sin(far_x*.27+clock*.21));
      c.wall=blend_light(night,0x49b6a6,opacity);
      if(halo==0)c={"▀",blend_light(c.wall,0x72cfbc,.30),night};
    } else if((far_x*31+height*91+419)%183==0)c={"·",0x95b5ce,night};
    const int u=(far_x+13)%55;
    const int summit=(far_x+13)/55;
    int peak=13-(summit*3%5)-std::abs(u-27)/2;
    if(u>33&&u<50)peak=std::max(peak,8-std::abs(42-u)/2);
    if(height<=peak) {
      c.wall=u<27?0x304462:0x283650;
      c.ink=u<27?0x71879e:0x526581;
      if(height>=peak-2)c.glyph=height==peak?(u<27?"╱":"╲"):"▀";
    }
    const int v=(near_x+7)%71;
    int ridge=8-std::abs(v-36)/3-((near_x+7)/71*3)%4;
    if(height<=ridge) {
      c.wall=v<36?0x1d2c44:0x172039;
      c.ink=v<36?0x415978:0x354563;
      if(height==ridge)c.glyph="▀";
      else if((v+height*2+71)%16==0)c.glyph="╱";
    }
    return c;
  }

  void draw_district_depth() {
    const int district=grid_.district;
    if(district<1||district>5||grid_.room_role==iceberg::RoomRole::Secret)return;
    const double row=aspect_*scale_;
    const double clock=state_.adventure.presentation_time;
    const int far_x=int(std::floor(state_.camera_x*.24/scale_));
    const int near_x=int(std::floor(state_.camera_x*.55/scale_));
    const double ground=grid_.spawn_y+kPlayerHeight;
    const int horizon=4+int(std::floor((13.6+(ground-16.-state_.camera_y)*.44)/row));
    for(int y=4;y<rows_-3;++y)for(int x=0;x<cols_;++x) {
      if(!scenery_space(x,y))continue;
      auto &cell=buffer_[y][x];
      const int height=horizon-y;
      Backdrop c;
      switch(district) {
        case 1:c=heating_works(far_x+x,near_x+x,height,clock);break;
        case 2:c=windowsill(far_x+x,near_x+x,height,clock);break;
        case 3:c=archive_stacks(far_x+x,near_x+x,height,clock);break;
        case 4:c=glasshouse(far_x+x,near_x+x,height,clock);break;
        case 5:c=crown_sky(far_x+x,near_x+x,height,clock);break;
      }
      if(cell.background!=iceberg_base_background())
        c.wall=blend_light(c.wall,cell.background,.52);
      cell={c.glyph,Color::Decor,false,false,0,c.ink,c.wall};
    }
    if(district==5) {
      // Wind carries flakes along a continuous world-space path. Freezing
      // the presentation clock also freezes the snow.
      for(int flake=0;flake<cols_/2;++flake) {
        const double age=clock*(1.+(flake%4)*.22);
        int x=int(std::floor(std::fmod(flake*43.+age*3.1+cols_-(near_x%cols_),cols_)));
        int y=4+int(std::floor(std::fmod(flake*17.+age*1.6+play_rows_+(horizon%play_rows_),play_rows_)));
        if(scenery_space(x,y)&&buffer_[y][x].glyph==" ")
          structure_cell(x,y,flake%3?"·":"⠂",flake%3?0x7087a8:0x9eaec3);
      }
    }
  }
  // Interior finishes for the old maintenance levels. Keep light sources
  // attached to the wiring, even while the camera crosses a room boundary.
  void draw_service_interior() {
    if(grid_.room_role!=iceberg::RoomRole::Secret)return;
    const int room=grid_.template_id;
    const bool station=room==iceberg::NightPlatformTemplate;
    const bool basement=room==200+iceberg::UnnumberedFloor;
    const bool power_cut=grid_.switch_flags&iceberg::BasementCircuitCut;
    const double row=aspect_*scale_;
    const int first=4+int(std::floor((32.-state_.camera_y)/row));
    int origin=int(std::floor(state_.camera_x/scale_));
    for(int y=4;y<rows_-3;++y)for(int x=0;x<cols_;++x) {
      if(!scenery_space(x,y))continue;
      int u=x+origin,v=y-first;
      int bay=(u+8)%28;
      const char *mark=" ";
      uint32_t ink=0x20323b,wall=0x0d171e;
      if(station) {
        // A run of recessed brick arches down the midnight platform.
        int span=std::abs((u+1)%25-12);
        int arch=v+2-std::max(0,span-5);
        wall=arch<0||span>=11?0x162028:0x0b121a;
        if(!arch||span==11){mark=span>5?(u%25<12?"╱":"╲"):"─";ink=0x30414d;}
        else if(v>=15&&v<20){mark=v==15?"═":"│";ink=0x1d2c37;}
      } else if(room==201) {
        // Relay banks on the internal telephone line.
        const int col=(u+3)%18;
        wall=0x101b23;
        if(v>=3&&v<=18&&col<=15) {
          if(col==0||col==15){mark="║";ink=0x293d44;}
          else if(v%3==0){mark="─";ink=0x31414a;}
          else if(col<=4&&v%3==1) {
            mark="▪";
            ink=(col*13+v+u/18)%7==0?0x996c49:0x394b48;
          } else if(col>=7&&col<=13){mark="▥";ink=0x26373e;}
          else wall=0x0a131a;
        }
      } else if(room==202) {
        // Curved edges and bolted hoops on the reservoir tanks.
        int radius=std::abs(bay-14);
        if(radius<=11&&v>=std::max(0,radius-7)) {
          wall=blend_light(0x10212a,0x243b43,std::max(0.,1.-std::abs(bay-10)/10.));
          if(v%6==4){mark=bay%5?"═":"▪";ink=0x35515b;}
          else if(bay==16){mark=v%3?"│":"┤";ink=0x49616a;}
        }
      } else {
        const bool panel=bay<=2||bay>=26;
        wall=basement?0x14151d:0x131e25;
        if(panel){wall=0x0e171c;mark=bay==2||bay==26?"║":" ";ink=0x26323b;}
        else if(v==4||v==16||v==17){mark=v==17?"▀":"─";ink=0x2a373f;}
        else if(v>=6&&v<9&&bay>=9&&bay<=19){mark="┄";ink=0x2b3940;}
        else if(v>=18){mark=u%6?" ":"│";wall=0x172129;}
      }
      put(y,x,{mark,Color::Decor,false,false,0,ink,wall});
    }
    auto lamp=[&](int pos,bool lit,bool existing) {
      const auto [cx,cap]=screen(pos,32);
      if(cx<-12||cx>=cols_+12)return;
      if(!existing) {
        for(int y=4;y<cap;++y)structure_cell(cx,y,"│",0x36464e);
        for(int i=-3;i<=3;++i)
          structure_cell(cx+i,cap,i==-3?"┌":i==3?"┐":"▄",lit?0xc6b68e:0x435261,0x27343a);
      }
      if(!lit)return;
      for(int y=std::max(4,cap+1);y<std::min(rows_-3,cap+23);++y) {
        double depth=y-cap,spread=3+depth*.46;
        for(int x=std::max(0,cx-int(spread));x<=std::min(cols_-1,cx+int(spread));++x) {
          if(!scenery_space(x,y))continue;
          auto &cell=buffer_[y][x];
          double strength=(1.-depth/23.)*(1.-std::abs(x-cx)/(spread+1));
          cell.background=blend_light(cell.background,room==202?0x4a9fb2:0xb78d64,strength*.32);
        }
      }
    };
    if(station) {
      const bool cleared=state_.adventure.task_items[1]&iceberg::side_flag(iceberg::SideFlag::PlatformCleared);
      for(int x:{8,28,48,68,87})lamp(x,x==8||cleared,true);
    } else if(basement) {
      for(int x:{14,32,56,79,103,132})
        lamp(x,x<65||(!power_cut&&std::fmod(state_.elapsed+x*.13,4.)>.37),true);
    } else for(int x:{9,26,38,50,62})lamp(x,x!=38,false);
  }
