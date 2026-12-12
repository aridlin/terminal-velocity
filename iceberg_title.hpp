// A moving cutaway of the iceberg, using the same two-colour cells as play.
  void title_field() {
    const double time=std::floor(state_.adventure.title_time*8.)/8.;
    const int sea=std::max(7,rows_*37/100);
    const int middle=cols_*26/100;
    const int radius=std::min({(cols_-14)/4,rows_-6,32});
    const int drop=std::max(7,rows_-sea-7);
    for(int y=0;y<rows_;++y)for(int x=0;x<cols_;++x) {
      const int dy=y-sea;
      const uint32_t sky=blend_light(0x07121f,0x21445a,clamp(double(y)/sea,0.,1.));
      const uint32_t water=blend_light(0x102e42,0x08131f,clamp(double(dy)/drop,0.,1.));
      const double shade=clamp((x-middle-radius+3.)/12.,0.,1.)*.84;
      auto bg=blend_light(dy<0?sky:water,0x0b1621,shade);
      const char *mark=" ";
      uint32_t fg=0x577389;
      if(dy<-1&&y>5&&(x*71+y*29)%109==13)mark="·";
      if(dy==0&&x<middle+radius+2){mark="∿";fg=0x4c8799;}
      if(dy>0&&x<middle+radius+1&&(x*23+dy*17+int(time*1.6))%97==8) {
        mark="∘";fg=0x2d5168;
      }
      put(y,x,{mark,Color::Decor,false,false,0,fg,bg});
    }
    const int left=middle-radius,right=middle+radius;
    const int crown=std::min(5,sea-5);
    for(int y=sea-crown;y<=sea+drop;++y) {
      const int dy=y-sea;
      const double t=double(std::max(0,dy))/drop;
      int reach=dy<0?std::max(1,radius+(dy*radius)/crown):
                   int(std::round(radius*(1.-t*t*.6-t*.4)));
      const int shift=dy<0?-dy/2:int(t*3);
      for(int x=middle+shift-reach;x<=middle+shift+reach;++x) {
        const int offset=x-middle-shift,edge=reach-std::abs(offset);
        uint32_t wall,ink;
        const char *glyph=" ";
        if(dy<0) {
          const bool sun=offset<-dy/2;
          wall=sun?0x669bb0:0x30546c;ink=sun?0xc1ebed:0x74a7bc;
          if(edge<3)glyph="▀";
          else if((x-dy*3)%11==0)glyph="╲";
          else if(x>middle+3&&edge>5)wall=0x25445d;
        } else {
          wall=offset<0?0x204356:0x172f45;
          ink=offset<0?0x58889d:0x39657c;
          if(dy==0){glyph="▀";ink=0x8ac7d3;}
          else if(edge<2){glyph=offset<0?"╲":"╱";wall=0x1c394b;}
          else if(edge<4||dy>=drop-1)glyph=(x+y)%3?"░":" ";
          else {
            const int floor=(dy-1)%4;
            const int unit=(x-left+dy/4*3)%9;
            wall=0x0d1d2b;
            if(floor==0){glyph=unit==0?"╪":"─";ink=0x436173;}
            else if(unit==0){glyph="│";ink=0x415b6e;}
            else if(floor==2&&unit>1&&unit<8) {
              const int flat=(x-left)/9+dy*11;
              bool lit=std::fmod(time+flat*2.7,23.)>6.;
              if(unit==4||unit==5){glyph="│";ink=0x4f4d45;}
              else {glyph="▀";ink=lit?0xf9bd6c:0x54748b;wall=lit?0x87523b:0x263e50;}
            }
            if(offset==0||offset==-1) {
              wall=0x243b4d;glyph=offset==0?"│":"║";ink=0x52798b;
              if(offset==0&&dy==1+int(time*1.5)%std::max(1,drop-3)){glyph="▣";ink=0xffd791;}
            }
          }
        }
        put(y,x,{glyph,Color::Decor,false,false,0,ink,wall});
      }
    }
    const int beacon=middle+crown/2;
    if(sea-crown-1>4&&!(cols_>=100&&rows_>=32&&sea-crown-1==6&&beacon>cols_/2-21))
      paint_text(sea-crown-1,beacon,"▪",std::fmod(time,3.)<.6?0xffcc75:0x72939c);
    if(right+4<cols_*55/100)paint_text(sea-1,right+1,"▟▄",0x80a4b8);
    if(rows_>=30&&state_.adventure.selected!=2&&state_.adventure.selected!=3) {
      const auto caption=tr("Miasto czeka na ciepło.","The city waits for warmth.");
      paint_text(rows_-5,middle-iceberg::cell_length(caption)/2,caption,0x86a5b7);
    }
  }

  void title_wordmark() {
    if(cols_<100||rows_<32) {
      center(2,"T E R M I N A L   V E L O C I T Y",Color::Gold);
      center(4,tr("P O D   P O W I E R Z C H N I Ą","B E N E A T H   T H E   S U R F A C E"),Color::Player);
      return;
    }
    // Seven-pixel letters retain their proportions in a 1:2 cell.
    constexpr int letters[][7]={
      {31,4,4,4,4,4,4},{31,16,16,30,16,16,31},{30,17,17,30,20,18,17},
      {17,27,21,21,17,17,17},{31,4,4,4,4,4,31},{17,25,25,21,19,19,17},
      {14,17,17,31,17,17,17},{16,16,16,16,16,16,31},
      {17,17,17,17,17,10,4},{31,16,16,30,16,16,31},{16,16,16,16,16,16,31},
      {14,17,17,17,17,17,14},{15,16,16,16,16,16,15},{31,4,4,4,4,4,31},
      {31,4,4,4,4,4,4},{17,17,10,4,4,4,4}
    };
    for(int i=0;i<16;++i)for(int x=0;x<5;++x)for(int y=0;y<7;y+=2) {
      int mask=16>>x;
      bool upper=letters[i][y]&mask,lower=y<6&&(letters[i][y+1]&mask);
      if(!upper&&!lower)continue;
      int col=(cols_-99)/2+i*6+(i>=8?4:0)+x;
      uint32_t color=i<8?blend_light(0xe1f4f4,0x8fc2d2,y/6.):
                          blend_light(0xffdb91,0xec9854,y/6.);
      put(1+y/2,col,{upper?(lower?"█":"▀"):"▄",Color::Text,false,false,0,color});
    }
    center(6,tr("P O D   P O W I E R Z C H N I Ą","B E N E A T H   T H E   S U R F A C E"),Color::Player);
  }

  void menu_choice(int y,int x,int width,const std::string &line,bool active) {
    for(int col=0;col<width;++col)
      if(active)put(y,x+col-1,{col==0?"▌":" ",Color::Text,false,false,0,0xffc674,0x433431});
    paint_text(y,x,line,active?0xffd18c:0xaac2cf,active);
  }
