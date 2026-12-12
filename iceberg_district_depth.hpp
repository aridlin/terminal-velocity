// Parallax layers in terminal cells. Far and near positions are quantised
// independently of gameplay so a platform always moves with its collision.
  struct Backdrop {
    const char *glyph=" ";
    uint32_t ink=0,wall=0;
  };
  Backdrop heating_works(int far,int near,int height,double clock) const {
    // Tall tapered smokestacks beyond three banks of copper accumulators.
    const int stack=far/24,flue=far%24;
    const int cap=16+(stack*13)%7;
    const int heat=std::max(0,12-std::abs(height-6));
    Backdrop c{" ",0x674335,blend_light(0x1c151d,0x623627,heat/12.)};
    if(flue>=5&&flue<=9&&height<=cap) {
      c.wall=flue==5?0x462831:0x281e27;
      if(height==cap||height==cap-3)c={"▀",0x805038,0x40252a};
      else if(height==cap-1&&flue==8)c={"▪",0xcc7548,0x442729};
      else if((cap-height)%5==0)c.glyph="┄";
    }
    const int tank=near/33,col=near%33;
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

  Backdrop windowsill(int far,int near,int height,double clock) const {
    // Violet dusk behind deep-set apartment windows and enclosed walkways.
    const int tower=far/17,px=far%17,roof=11+(tower*5)%9;
    Backdrop c{" ",0x554263,blend_light(0x19172c,0x604354,clamp((22.-height)/16.,0.,1.))};
    if(height<roof&&px<15) {
      c.wall=px<10?0x30273e:0x251f36;
      if((roof-height)%3==0&&px%4==2)c={ "▪",(tower+px+height)%4==1?0xab7456u:0x544263u,c.wall};
    }
    const int wing=near/37,col=near%37;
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

  void draw_district_depth() {
    const int district=grid_.district;
    if(district<1||district>2||grid_.room_role==iceberg::RoomRole::Secret)return;
    const double row=aspect_*scale_;
    const double clock=state_.adventure.presentation_time;
    const int far=int(std::floor(state_.camera_x*.24/scale_));
    const int near=int(std::floor(state_.camera_x*.55/scale_));
    const double ground=grid_.spawn_y+kPlayerHeight;
    const int horizon=4+int(std::floor((13.6+(ground-16.-state_.camera_y)*.44)/row));
    for(int y=4;y<rows_-3;++y)for(int x=0;x<cols_;++x) {
      if(!scenery_space(x,y))continue;
      auto &cell=buffer_[y][x];
      const int height=horizon-y;
      auto c=district==1?heating_works(far+x,near+x,height,clock):
                         windowsill(far+x,near+x,height,clock);
      if(cell.background!=iceberg_base_background())
        c.wall=blend_light(c.wall,cell.background,.52);
      cell={c.glyph,Color::Decor,false,false,0,c.ink,c.wall};
    }
  }
