#pragma once

namespace iceworld {
struct TraversalInspection {
  iceberg::Text title, body;
  iceberg::TraversalStudy study;
};

inline constexpr TraversalInspection CargoSling{
  {"Zawiesie ładunkowe","Cargo sling"},
  {"Zaczekaj, aż zawiesie dobije do pomostu. Wskocz na skrzynię i przejedź nad wodą.",
   "Wait for the sling to dock. Jump onto the crate and ride it across the water."},iceberg::TraversalStudy::Sling};
inline constexpr TraversalInspection StockCrate{
  {"Suwnica magazynowa","Warehouse crane"},
  {"Wskocz na skrzynię, gdy zbliży się do regału. Z drugiego końca przeskocz na wyższą półkę.",
   "Board the crate as it nears the rack. Jump from its far stop to the next shelf."},iceberg::TraversalStudy::Sling};
inline constexpr TraversalInspection PressurePiston{
  {"Tłok ciśnieniowy","Pressure piston"},
  {"Gdy tłok zatrzyma się przy pomoście, wskocz na głowicę. Naciśnij jednocześnie dół i skok, by wybić się wysoko.",
   "Board the piston head when it stops at the landing. Press Down and Jump together for a high launch."},iceberg::TraversalStudy::Piston};
inline constexpr TraversalInspection TurbineDraft{
  {"Strumień z turbiny","Turbine draft"},
  {"Prąd powietrza narasta i słabnie. Wejdź, gdy strumień jest mocny, i daj się ponieść. Podczas zrywu wiatr cię nie pcha.",
   "The airflow builds and fades. Enter when it is strong and let it carry you. A dash cuts through the airflow."},iceberg::TraversalStudy::Turbine};
inline constexpr TraversalInspection SteamVent{
  {"Zawór parowy","Steam vent"},
  {"Przed wyrzutem pary zawór klika i puszcza małe obłoki. Przejdź po wyrzucie, kiedy rura ucichnie.",
   "The valve clicks and gives off wisps before a blast. Cross after the blast when the pipe goes quiet."},iceberg::TraversalStudy::Vent};
inline constexpr TraversalInspection LinkedBalconies{
  {"Balkony z przeciwwagą","Counterweighted balconies"},
  {"Gdy lewy balkon się wznosi, prawy opada. Przeskocz przez środkowy dach i wjedź drugim balkonem na górę.",
   "As the left balcony rises, the right one descends. Cross the middle roof and ride the other balcony up."},iceberg::TraversalStudy::Balcony};
inline constexpr TraversalInspection CableBalcony{
  {"Balkon na linie","Cable balcony"},
  {"Balkon zatrzymuje się przy końcach liny. Wejdź z podestu, przejedź nad ulicą i wysiądź po drugiej stronie.",
   "The balcony stops at both ends of its cable. Board from the landing, cross the street and step off on the other side."},iceberg::TraversalStudy::Balcony};
inline constexpr TraversalInspection LooseMasonry{
  {"Luźny gzyms","Loose cornice"},
  {"Spod gzymsu sypie się pył, zanim spadnie gruz. Przeczekaj poza miejscem upadku i przejdź, gdy blok minie.",
   "Dust falls before the masonry drops. Wait outside the drop zone and pass once the block has fallen."},iceberg::TraversalStudy::Cornice};
inline constexpr TraversalInspection RisingRack{
  {"Podnoszony regał","Rising rack"},
  {"Wskocz na górną półkę, kiedy regał zjedzie. Zabierze cię do podestu wyżej.",
   "Jump onto the top shelf when the rack comes down. It carries you up to the next landing."},iceberg::TraversalStudy::Rack};
inline constexpr TraversalInspection Scanner{
  {"Skaner archiwum","Archive scanner"},
  {"Bursztynowy sygnał ostrzega przed skanem. Zaczekaj poza torem czerwonej wiązki, a potem przejdź w przerwie.",
   "The amber signal warns of a scan. Stay clear of the red beam and cross in the gap between sweeps."},iceberg::TraversalStudy::Scanner};
inline constexpr TraversalInspection TowGuide{
  {"Wyciąg linowy","Cable tow"},
  {"Przytrzymaj skok pod uchwytem. Przy górnej podporze naciśnij skok ponownie, by wskoczyć na lód. W dół puszcza uchwyt.",
   "Hold Jump beneath the handle. At the top, press Jump again toward the ice. Press Down to let go."},iceberg::TraversalStudy::CableTow};
inline constexpr TraversalInspection SwingVineGuide{
  {"Pnącze do huśtania","Swing vine"},
  {"Przytrzymaj skok, gdy zbliżasz się do końca pnącza. Puść kierunek. Steruj zgodnie z ruchem, by przyspieszyć, lub przeciwnie, by zwolnić. Skocz ponownie, by się odbić.",
   "Hold Jump as you approach the vine tip to catch it. Release direction, then steer with the swing to speed up or against it to brake. Press Jump again to launch."},iceberg::TraversalStudy::Vine};
inline constexpr TraversalInspection Flytrap{
  {"Muchołówka","Flytrap"},
  {"Liście drżą przed zatrzaśnięciem. Przeskocz nad nimi po ugryzieniu, kiedy roślina znów spokojnie się otworzy.",
   "The leaves shiver before the jaws snap. Jump over after the bite when the plant has opened again."},iceberg::TraversalStudy::Flytrap};
inline constexpr TraversalInspection BrittleIce{
  {"Kruchy lód","Brittle ice"},
  {"Obciążony lód najpierw pęka, a po chwili się zapada. Wyląduj i odbij się od razu.",
   "This ice cracks under your weight, then gives way. Land and jump off immediately."},iceberg::TraversalStudy::Ice};
inline constexpr TraversalInspection Crosswind{
  {"Boczny wiatr","Crosswind"},
  {"Smugi pokazują kierunek wiatru. Skocz, gdy wiatr wieje w stronę półki. Zryw na chwilę uniezależnia cię od podmuchu.",
   "The streaks show which way the wind is blowing. Jump when it blows toward the landing. A dash briefly cuts through the gust."},iceberg::TraversalStudy::Wind};

inline constexpr TraversalInspection WindowBoxes{
  {"Skrzynki na parapecie","Window boxes"},
  {"Szczypiorek wyrasta z trzech skrzynek po herbacie. Pod ostatnią wisi kartka: „Podlewa mieszkanie 12. Zbiera cała klatka.”",
   "Chives grow in three old tea crates. A note under the last one reads, ‘Flat 12 waters. The whole stairwell gets a share.’"},
  iceberg::TraversalStudy::WindowBoxes};
inline constexpr TraversalInspection EstateTramSign{
  {"Tablica linii 02","Line 02 sign"},
  {"Pod strzałką ktoś dopisał kredą: „Ostatni kurs czeka na zmianę z pieców.”",
   "Somebody chalked a note below the arrow: ‘Last tram waits for the boiler shift.’"},
  iceberg::TraversalStudy::TramSign};
inline constexpr TraversalInspection EstateNoticeCase{
  {"Gablota spółdzielni","Housing notice case"},
  {"W dolnym rogu, pod okólnikiem o ciszy nocnej, przypięto przepis na ciasto ze szczypiorkiem.",
   "A recipe for chive cake is pinned beneath the quiet-hours notice in the bottom corner."},
  iceberg::TraversalStudy::NoticeCase};
struct EstateBackdrop {
  Rect anchor;
  const TraversalInspection *description=nullptr;
};
inline EstateBackdrop estate_backdrop(const EngineGrid &room) {
  if(room.district!=2||room.template_id<24||room.template_id>=36)return {};
  const auto &path=pattern(room.template_id).path;
  const auto platform=path[path.size()/2];
  switch(room.template_id%12) {
    case 0:case 8:return {{double(platform.x),platform.y-6.,9.,6.},&EstateTramSign};
    case 7:return {{platform.x-3.,platform.y-9.,7.2,9.},&EstateNoticeCase};
    case 3:case 10:case 11:return {{double(platform.x),platform.y-4.,8.4,4.},&WindowBoxes};
    default:return {};
  }
}

// Pick the same small object for the HUD and the inspector.
inline std::optional<iceberg::InspectionArt> nearby_small_inspection(const EngineGrid &room,const GameState &state) {
  using Art=iceberg::InspectionArt;
  const auto close=[&](double x,double y) {
    return std::hypot(state.player.x+.45-x,state.player.y+.6-y)<2.8;
  };
  for(size_t i=0;i<room.sweets.size();++i)
    if(!state.collected[i]&&close(room.sweets[i].first,room.sweets[i].second))return Art::Coin;
  for(auto [x,y]:room.refills)if(close(x,y))return Art::Refill;
  for(auto [x,y]:room.checkpoint_points)if(close(x,y))return Art::Lamp;
  return std::nullopt;
}

inline const TraversalInspection *nearby_traversal_inspection(const EngineGrid &room,const GameState &state) {
  if(!room.adventure_level||room.room_role!=iceberg::RoomRole::Traverse)return nullptr;
  const Rect courier=state.player.rect();
  const double x=courier.x+courier.w*.5,y=courier.bottom()-.4;
  const TraversalInspection *nearest=nullptr;
  double best=100.;
  const auto consider=[&](Rect r,const TraversalInspection &description) {
    const double dx=x-std::clamp(x,r.left(),r.right());
    const double dy=y-std::clamp(y,r.top(),r.bottom());
    if(std::abs(dx)>3.5||std::abs(dy)>5.5)return;
    const double distance=dx*dx+dy*dy;
    if(distance<best){best=distance;nearest=&description;}
  };
  for(size_t i=0;i<room.platforms.size();++i) {
    const auto &deck=room.platforms[i];
    const auto *description=deck.harbor_sling?(room.template_id==19?&StockCrate:&CargoSling):deck.pressure_piston?&PressurePiston:
        deck.estate_balcony?(room.template_id==31?&LinkedBalconies:&CableBalcony):deck.archive_rack?&RisingRack:
        deck.fragile&&(deck.icy||deck.rime_shelf)?&BrittleIce:nullptr;
    if(!description)continue;
    consider(deck.at(state.elapsed),*description);
    // Both docks remain inspectable while the deck is away.
    if(deck.dx!=0.||deck.dy!=0.)for(int end:{-1,1}) {
      auto dock=deck.base;
      dock.x+=end*deck.dx;dock.y+=end*deck.dy;
      consider(dock,*description);
    }
  }
  for(const auto &pulse:room.pulses) {
    if(!pulse.powered(room.switch_flags))continue;
    switch(pulse.kind) {
      case PulseKind::Steam:consider(pulse.area,SteamVent);break;
      case PulseKind::Masonry:consider(pulse.area,LooseMasonry);break;
      case PulseKind::Scanner:consider(pulse.area,Scanner);break;
      case PulseKind::Flytrap:consider(pulse.area,Flytrap);break;
      default:break;
    }
  }
  for(const auto &tow:room.tows) {
    const auto [x,y]=tow.handle(state.elapsed);
    consider({x,y,0.,0.},TowGuide);
    consider({tow.x,tow.y,0.,0.},TowGuide);
    consider({tow.end_x,tow.end_y,0.,0.},TowGuide);
  }
  for(const auto &vine:room.vines) {
    const auto [tip_x,tip_y]=vine.tip(state.vine_time());
    consider({tip_x,tip_y,0.,0.},SwingVineGuide);
    const double reach=vine.length*std::sin(SwingVine::MaxAngle);
    const double height=vine.y+vine.length*std::cos(SwingVine::MaxAngle);
    for(double dock:{vine.x-reach,vine.x+reach})consider({dock,height,0.,0.},SwingVineGuide);
  }
  for(const auto &field:room.air_fields) {
    if(!field.active(room.switch_flags))continue;
    if(field.turbine)consider(field.area,TurbineDraft);
    else if(room.district==5&&field.ax!=0.)consider(field.area,Crosswind);
  }
  if(!nearest) {
    const auto backdrop=estate_backdrop(room);
    if(backdrop.description)consider(backdrop.anchor,*backdrop.description);
  }
  return nearest;
}
} // namespace iceworld
