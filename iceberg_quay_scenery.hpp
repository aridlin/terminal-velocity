// RenderGrid members. The far wall and housing move more slowly than the
// quay. All decoration sits behind collision, the courier and route signals.
  void draw_quay_depth() {
    if(grid_.template_id!=600&&grid_.template_id!=601)return;
    const double clock=state_.adventure.presentation_time;
    const double row=aspect_*scale_;
    const double quay=grid_.template_id==600?48.:55.;
    const int far_x=int(std::floor(state_.camera_x*.24/scale_));
    const int near_x=int(std::floor(state_.camera_x*.56/scale_));
    const int horizon=4+int(std::floor((12.8+(quay-16.8-state_.camera_y)*.52)/row));
    constexpr int roofs[]={6,9,7,5,11,8,7,10,5,8,6,9};
    constexpr int peaks[]={12,10,9,15,12,8,10,13,11,14,9,10};
    for(int y=4;y<rows_-3;++y)for(int x=0;x<cols_;++x) {
      auto &cell=buffer_[y][x];
      if(cell.color==Color::Solid&&cell.glyph!="█") {
        // Masonry details are inset into the wall, never black cutouts.
        cell.background=iceberg::Districts[0].stone;
        cell.rgb=0x284958;
      }
      if(cell.color!=Color::Default&&cell.color!=Color::Decor)continue;
      if(cell.background==water_surface_background||cell.background==water_depth_background)continue;
      const int altitude=horizon-y;
      const int far=far_x+x+4,near=near_x+x+9;
      const int tower=far/12,face=far%12,house=near/15,col=near%15;
      const int roof=roofs[house%12],peak=peaks[tower%12];
      // The blue open space is brightest just over the distant rooftops.
      const double fog=clamp((20.-altitude)/14.,0.,1.);
      uint32_t bg=blend_light(0x0b1621,0x244556,fog);
      uint32_t fg=0x345567;
      const char *mark=" ";
      if(altitude<peak&&face<11) {
        bg=face<8?0x182e3d:0x142737;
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
        fg=0x2a4350;
        if(altitude==roof)mark=col==0?"╭":col==13?"╮":"─";
        else if(col==0||col==10)mark="│";
        else if((roof-altitude)%3==2&&col>=2&&col<=8&&col%3!=1) {
          // A few flats wake up at a time, in a repeatable pattern.
          const int unit=house*17+(roof-altitude)*5+col/3;
          const double phase=std::fmod(clock+unit*7.7,31.);
          bool lit=unit%5==1||(unit%4==0&&phase<16.);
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

  void quay_facade(double x,double feet,int width,int height,uint32_t color) {
    auto [left,bottom]=screen(x,feet);
    for(int y=std::max(4,bottom-height);y<std::min(rows_-3,bottom);++y)
      for(int col=std::max(0,left);col<std::min(cols_,left+width);++col) {
        auto &cell=buffer_[y][col];
        if(cell.color==Color::Decor||cell.color==Color::Default)
          cell={" ",Color::Decor,false,false,0,0,color};
      }
  }

  void draw_post_office() {
    auto [left,feet]=screen(3,48);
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
