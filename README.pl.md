# Terminal Velocity — Pod powierzchnią

Platformówka o kurierze w mieście zbudowanym wewnątrz ogromnej góry lodowej. Poczta nie dochodzi, ciepło ucieka, a ktoś musi wejść tam, gdzie administracja dawno przestała zaglądać.

**Terminal jest właściwą grą.** Sceneria, portrety i animowane postacie korzystają z Unicode: bloków, Braille’a, ramek i liter. Wersja okienkowa pokazuje **ten sam obraz z komórek**, używając dołączonych fontów. Nie jest osobnym opracowaniem graficznym.

[English guide](README.md) · [Trasy klasyczne](docs/LEGACY.pl.md) · [Rozwój gry](DEVELOPMENT.md)

Zwykłe rozmowy pojawiają się litera po literze, z krótkimi nagranymi głosami. Finał w Koronie ma polskie i angielskie kwestie głosowe z napisami. **E / Enter** pokazuje od razu całą stronę; kolejne naciśnięcie przechodzi dalej. **P** wstrzymuje rozmowę.

## Co można zagrać

Podróż obejmuje **Dolną Przystań**, **Ciepłownię Łazarz**, **Osiedle Parapet**, **Archiwum Ciszy** **Ogrody Podszronu** i **Koronę**: sześć osad, 84 zaprojektowane szablony tras, naukę ruchu, maszyny, ruchome barki, ratunek dla konduktora i dostawę przesyłki, której lepiej nie przewracać. Osiem zadań mieszkańców daje dostęp do listów, skrótów serwisowych i tramwajowych, przejścia przez dach, ogrodu w przystani, strojów i prób mistrzowskich.

Żetony transportowe odnawiają zryw. Dwanaście otwiera próbę mistrzowską, a dwadzieścia cztery otwierają objazd latarni przyboju w Dolnej Przystani. Liczą się żetony z dzielnic kampanii albo z jednej niekończącej się wyprawy.

Historia prowadzi za oryginalnym planem sieci przez ogrody do pękniętej Korony. Nawadnianie rozwija żywe mosty; podwieszone wózki i przeciwwagi prowadzą do latarni. Po uruchomieniu obiegów wracasz na grywalny poranny obchód w przystani. Automatyczne przejście ze wszystkimi ośmioma zadaniami zajmuje około 35 minut aktywnej symulacji oraz 15 minut szacowanego czytania — **nie jest to zmierzony czas pierwszego gracza**. Zakładany czas 100–140 minut gry człowieka nie został potwierdzony.

Po zakończeniu można wrócić do mieszkańców i stałych tras, ruszyć na wyprawę bez końca albo sprawdzić się w sześciu próbach mistrzowskich. Każda składa się z siedmiu trudniejszych sal i egzaminu ruchowego. Rekord czasu, najmniejsza liczba powrotów i najlepszy zbiór zapisują się niezależnie. Własne seedy mają osobne rekordy. Ukończenie próby daje odznakę widoczną na postaci i strój.

Dialog pojawia się litera po literze. **E / Enter** podczas pisania pokazuje tekst od razu i zachowuje to tempo do końca rozmowy; każdą stronę nadal zatwierdzasz osobno. Długi tekst dzieli się na strony w małych oknach. **P** zatrzymuje rozmowę.

Wydania komputerowe uruchamiają się po polsku. Pierwsza wizyta w przeglądarce wybiera język według jej ustawień (polski dla polskich preferencji, angielski w pozostałych przypadkach); zapis gry i ręczny wybór mają pierwszeństwo. **PL / EN** przy wejściu do gry w przeglądarce lub **L** w grze zmienia język dialogów, celów i sterowania. Warto rozglądać się uważnie, ale dodatkowe odkrycia nie blokują zwykłej historii.

## Uruchamianie

Linux, w terminalu:

```sh
./play.sh
./play.sh --ssh                 # bez pomocnika evdev
./play.sh --terminal-view       # te same znaki i grafika w oknie SDL
./ghostty-play.sh               # nowe okno Ghostty
```

Podróż fabularna obsługuje **34×24 komórki** albo szeroki układ **56×20**; zalecane **110×34**. Klasyczne trasy wymagają **76×24**. Okno można skalować; **F11** przełącza pełny ekran. **Ctrl +/−** zmienia wielkość komórek, a **Ctrl 0** ją resetuje; ekrany o dużej gęstości pikseli skalują się automatycznie. Domyślnie utrata fokusu podczas gry włącza pauzę. **Enter/P** wznawia. Możesz to wyłączyć w ustawieniach.

Windows 10/11 x64: rozpakuj całą paczkę, uruchom **play.cmd** w Windows Terminal albo **play-window.cmd** dla wersji okienkowej. Zachowaj katalog `assets/` obok plików wykonywalnych. Wersja okienkowa potrzebuje też dołączonego `SDL2.dll`; terminalowa nie potrzebuje SDL. Administrator nie jest wymagany.

Domyślne wejście linuksowe używa zdarzeń naciśnięcia i zwolnienia klawiszy z evdev. Jeżeli urządzenie nie jest dostępne, launcher pyta lokalnie o sudo: pomocnik otwiera klawiaturę, trwale porzuca uprawnienia i uruchamia grę jako zwykły użytkownik. Nie zmienia grup ani praw urządzeń. `--ssh` i wersja okienkowa nie używają tego pomocnika.

## Sterowanie

| Klawisz | Działanie |
| --- | --- |
| A/D lub lewo/prawo | Ruch |
| Spacja, W lub góra | Przytrzymaj, by skoczyć wyżej lub sięgnąć do krawędzi po zrywie. Na pnączu puść kierunek, potem steruj zgodnie lub przeciwnie do ruchu i skocz ponownie. |
| X lub Shift + kierunek | Zryw |
| S/dół | W biegu na stałym podłożu rozpocznij ślizg. Skocz w trakcie ślizgu, by zachować prędkość. W powietrzu szybko opadnij, rozbij kruche podłoże lub zeskocz z platformy. Na tłoku wciśnij dół i skok, by wybić się wysoko. |
| E/F | Rozmowa, obsługa maszyny, zabranie przedmiotu zadania |
| B | Oględziny z osobną, szczegółową ilustracją; B zamyka bez obsługi maszyny; odczyt manometrów zapisuje dowód |
| E/Enter | Dalsza rozmowa/opis oględzin albo przejście po ukończeniu sali |
| R | Szybki powrót do lampy |
| Tab | Księga zadań; B zmienia zakładkę, W/S wybiera, E ustawia cel lub otwiera zapis |
| J | Mapa podróży; B przełącza dzielnice/trasę, W/S wybiera cel lub odcinek, Enter podróżuje, gdy przejazd jest dostępny |
| P/Escape | Pauza lub zamknięcie panelu |
| M | Menu główne |
| U | Wyciszenie |
| Q | Zapis i wyjście |

Złoty tułów oznacza gotowy zryw, niebieski — zużyty albo chwilowo ograniczony przez przesyłkę. Wiszące turkusowe ogniwa **▥** odnawiają zużyty zryw. Pusta obudowa rozświetla się ponownie po 2,5 sekundy. Żetony **◆** są opcjonalne. Lampy wyznaczają punkty powrotu. Jasne krawędzie platform są fizyczne, przygaszona architektura jest tłem. Zryw nie chroni przed czerwonym zagrożeniem.

Trzy techniki: **zryw po ziemi i natychmiastowy skok** zachowuje rozpęd; **zryw w górę przy ścianie, potem skok** wybija od ściany; **skok z wznoszącej się windy** przejmuje jej prędkość. Przytrzymaj kierunek ruchu i skocz pod koniec zrywu po ziemi. Masz jeszcze 67 ms po jego zakończeniu. Im później skoczysz, tym krócej utrzymasz rozpęd. Lekcje mają bliskie punkty powrotu, a trasy mistrzowskie łączą te ruchy.

W menu wybierzesz kontynuację, nową historię, wyprawę bez końca, próbę, ustawienia lub klasyczne trasy. **J** przy wyprawie/próbie zmienia odblokowaną dzielnicę. **Enter** wznawia zapisany bieg; **R/N** zaczyna świeży. Nowa historia wymaga potwierdzenia i zastępuje postęp fabularny; zachowuje rekordy, stroje oraz osobne wyprawy.

## Seedy i zapis

```sh
./play.sh --expedition --seed 73
./play.sh --trial --seed 73 --district 2
./play.sh --campaign --language en
./play.sh --legacy --summit
```

Dzielnice odblokowuje historia. Próby odblokowuje zadanie Kuby albo koniec dostępnego otwarcia. Nowa wyprawa bez jawnego seedu dostaje nowy układ; `--seed` pozwala powtarzać dokładnie to wyzwanie. Dla zgodności **samo `--seed` nadal wybiera dawną ekspedycję proceduralną** — dodaj `--campaign`, `--expedition` lub `--trial`, aby wybrać górę lodową.

Śmierć i kontynuacja nie losują terenu ponownie. Wracasz do ostatniej lampy; postęp rozmów i zadań pozostaje. Kampania, wyprawa i próba mają osobne punkty kontynuacji. Zapis jest sprawdzany i zastępowany atomowo, z kopią odzyskiwania.

- Linux: `$XDG_STATE_HOME/terminal-velocity/progress.dat.iceberg`, zwykle `~/.local/state/terminal-velocity/progress.dat.iceberg`.
- Windows: `%LOCALAPPDATA%/TerminalVelocity/progress.dat.iceberg`.
- `TV_ICEBERG_FILE` wybiera osobny profil. `TV_PROGRESS_FILE` zmienia ścieżkę dawnych rekordów i domyślną ścieżkę towarzyszącego pliku `.iceberg`.

Stary `progress.dat` pozostaje nienaruszony. Kopiuj oba pliki przy robieniu kopii zapasowej. Gra nie nadpisuje zapisu z nowszej wersji. Zapis na końcu otwarcia będzie mógł kontynuować podróż po dodaniu dalszych dzielnic.


Przy kolejnym zapisie gra zachowuje nieczytelne pliki z końcówką `.unreadable`. W przeglądarce można pobrać ostatni nieczytelny zapis i jego kopię po wybraniu odpowiedniego miejsca zapisu.
Wybierz **Ustawienia → 6 Zapisy i przegląd zmian**, aby przełączać się między trzema zapisami. Dotychczasowy zapis jest w pierwszym miejscu. Tylko ono synchronizuje się z kontem w przeglądarce. W wersji komputerowej możesz uruchomić grę z `--save-slot 2` lub `--save-slot 3`.

**Przegląd zmian** pozwala wypróbować przykładowe pokoje i zobaczyć, co się w nich zmieniło. Wyjście prowadzi do kolejnego przykładu. W menu pauzy zmienisz pokój strzałkami **↑ / ↓**. Klawisz **M** wraca do listy. Postęp w przeglądzie nie jest zapisywany.

W przeglądzie naciśnij **N**, żeby rozpocząć serię tras parkourowych przy żurawiu portowym. **R** przywraca początkowe położenie ruchomych platform i rozpoczyna pokój od nowa. Wersję SDL można też uruchomić z opcjami `--terminal-view --scene parkour`.

Naciśnij **B** w menu głównym, by rozwiązać sześć zagadek dzielnic. Zbierz oba żetony, by otworzyć bramę. **R** resetuje pokój, **P** i **↑ / ↓** zmieniają pokój, a **M** wraca do menu bez zmian w kampanii. Wersja SDL obsługuje też opcje `--terminal-view --scene puzzles`.

Naciśnij **E** w menu głównym, by uciec przed ciemnością. Czas rusza po pierwszym ruchu. Każdy żeton odsuwa ciemność, a gdy ta się zbliża, narastają dwie warstwy muzyki. Po złapaniu powtarzasz bieżącą dzielnicę.

W zagadkach i podczas ucieczki naciśnij **E** przy lampie, by podjąć się dostawy. Bateria działa cztery sekundy, a każdy żeton dodaje 0,4 s. Szkło blokuje zryw. Aby ostemplować paczkę, złap pnącze lub wyciąg. Zbierz oba żetony i dotrzyj do odbiornika przy bramie, by zyskać dodatkowy zryw w powietrzu w kolejnym pokoju.

Naciśnij **X** w menu, aby uruchomić **Ucieczkę bez końca**. Każda runda prowadzi przez sześć dzielnic w losowej kolejności. Trzy warianty każdej dzielnicy zmieniają lądowisko i położenie żetonów. Masz trzy życia. Upadek, złapanie, rozładowanie baterii lub ręczny powrót kosztują jedno. Za odcinek zdobywasz 100 punktów, za dostawę kolejne 50. Przy wyjściu wybierz **Enter** lub **E**, by w następnym odcinku uciekać przed szybszą ciemnością za podwójne punkty. Rekord obowiązuje do zamknięcia gry.

## Dźwięk i SSH

Nagrania muzyczne, woda przystani, maszyny ciepłowni, kroki po różnych materiałach i sygnały postaci używają wspólnego silnika audio. W ustawieniach **1/2/3** zmienia poziom muzyki/efektów/otoczenia, **4** wybiera odblokowany strój. Źródła, licencje, modyfikacje i sumy kontrolne są w [credits](assets/audio/CREDITS.txt) i [manifeście](assets/audio/manifest.json).

SSH domyślnie milczy. `--audio` odtwarza dźwięk na zdalnym komputerze z grą, nie przesyła go do klienta. `--mute` uruchamia bez dźwięku.

`--ssh` negocjuje zdarzenia klawiatury kitty, w tym zwolnienia i kombinacje. W trybie podstawowym **A/D rozpoczyna bieg, S zatrzymuje, Spacja skacze, X robi zryw**. **I/O** robi zryw w górę/dół; bieżący kierunek biegu daje skos, więc przed pionowym zrywem naciśnij S. Skok ma stały czas przytrzymania. `--ssh-basic` wymusza ten wariant.

## Duchy na żywo

```sh
./terminal_velocity --relay 27888
./play.sh --expedition --seed 73 --connect HOST:27888 --room friends
```

Używajcie tej samej wersji gry, dzielnicy, trybu i seedu. Duchy pokazują się tylko na zgodnych trasach, nie mają kolizji i znikają w menu, rozmowie oraz po utracie fokusu. Góra lodowa wymaga aktualnego relaya; klasyczne trasy pozostają osobne. Relay używa UDP. Nazwa pokoju grupuje graczy, nie jest hasłem. Nie ma wspólnego stanu fabuły ani nagranych powtórek.

## Budowanie i testy

C++20 i make wystarczą do `make terminal_velocity`. Cała gra: `make -j2 all` — okno wymaga dodatkowo SDL2 i FreeType. Pakiety Debian/Ubuntu: `g++ make pkg-config libsdl2-dev libfreetype6-dev`; Arch/CachyOS: `base-devel pkgconf sdl2-compat freetype2`.

`make test` sprawdza dawną fizykę i sieć, 10 000 seedów strukturalnie, 1000 tras zwykłymi wejściami, postęp historii i zadań, boczne drogi, próby, polskie/angielskie dialogi w pięciu rozmiarach od 34×24 do 110×34, przerwane zapisy oraz oba frontendy SDL. `python tools/test_iceberg_tui.py` (pyte) sprawdza prawdziwy TUI w PTY. Dodatkowo: `./iceberg_tests 10000 1000 expert` i `./iceberg_branch_tests 2`.

Windows w MSYS2 UCRT64: `make windows windows-tests MINGW_CXX=g++ MINGW_WINDRES=windres`. Dla okna zainstaluj pakiety SDL2/FreeType UCRT64 i zbuduj `make terminal_velocity_sdl.exe MINGW_CXX=g++`. Cross-build na Linuxie z MinGW-w64: `tools/build_windows_sdl.sh`, z przypiętymi i sprawdzanymi zależnościami. [Licencje bibliotek](THIRD_PARTY.md).

CI testuje Linux i natywną logikę/terminal Windows. Jego dotychczasowy artefakt Windows zawiera terminal; osobno przygotowana paczka okienkowa zawiera też SDL EXE i DLL. Okno Windows sprawdzono przez cross-build i Wine; fizyczna klawiatura/GPU Windows wymagają osobnego sprawdzenia.

`--diagnostic` zachowuje dawny graficzny frontend. Event JP2, górskie rozdziały i Szczyt są w **Trasach klasycznych**; opisuje je [dawna instrukcja](docs/LEGACY.pl.md).

Wejście gościnne SSH: `ssh -t gra@prol.aridlin.pl`. Każda anonimowa wizyta ma osobny, tymczasowy zapis na maksymalnie dwie godziny; ponowne połączenie rozpoczyna nową wizytę.

## Wyścig i współpraca online (wersja rozwojowa)

Wybierz Multiplayer w menu głównym, aby utworzyć pokój dla dwóch kurierów lub dołączyć przez sześciocyfrowy kod. Wyścig ma osiem pokoi, osobny postęp i czas każdego gracza. Współpraca dzieli przełączniki, zebrane przedmioty, stan kruchych platform i punkty kontrolne; przy wyjściu muszą znaleźć się obaj kurierzy. Enter/E potwierdza gotowość. Serwer prowadzi symulację 120 Hz i wysyła skompresowane klatki Unicode 30 Hz; opóźnienie sieci wpływa na reakcję sterowania. Zapisy kampanii i rekordy solo są osobne.

Obaj kurierzy wybierają tę samą trasę w poczekalni. **Enter** uruchamia osiem klasycznych pokoi, **X** sześć dzielnic z ucieczką przed ciemnością. W wyścigu każdy ponawia próbę osobno. We współpracy kurierzy dzielą żetony, kruche podłoże i powroty. Raz na pokój naciśnij **E**, by odsunąć ciemność od partnera, nawet gdy czekasz już przy bramie. Obaj musicie dotrzeć do wyjścia. Podczas ucieczki pauza i mapa są wyłączone.

W przeglądarce dostępne są przyciski wyścigu, współpracy i dołączania, z klawiaturą dotykową wewnątrz obrazu gry. Instrukcje serwera i argumenty uruchomienia: [multiplayer/README.md](multiplayer/README.md). Działanie publicznej usługi wymaga osobnego sprawdzenia.
