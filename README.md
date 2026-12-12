# SGBM Point Cloud — chmura punktów z pary zdjęć stereo

Projekt zaliczeniowy z przedmiotu **C++ (IGP 2026)**, temat 5: *Semi-global block matching*.

Program wczytuje parę zrektyfikowanych zdjęć stereo, liczy mapę dysparycji algorytmem
**Semi-Global Block Matching** z biblioteki OpenCV (`cv::StereoSGBM`), zamienia ją na
**chmurę punktów 3D** (plik `.ply` z kolorami) i — jeśli dostępne są dane referencyjne —
**ocenia dokładność** wyniku (MAE, RMSE, procent błędnych pikseli).

## Autorzy (kontrybutorzy)

| Osoba | Zakres pracy |
|---|---|
| Laura Wojtyla | konfiguracja projektu (CMake), README, program główny (`main.cpp`) |
| Natalia Kadłuczka | wczytywanie kalibracji, mapa dysparycji (SGBM), przykładowe dane wejściowe |
| Katarzyna Drożdż | chmura punktów i zapis PLY, ewaluacja wyników, skrypt generujący dane |

## Wymagania

- kompilator C++ obsługujący **C++17** (g++ ≥ 8, clang ≥ 7, MSVC 2019+)
- **CMake ≥ 3.10**
- **OpenCV 4.x** (moduły: core, imgproc, imgcodecs, calib3d)
- *(opcjonalnie)* Python 3 + `numpy` + `opencv-python` — tylko do ponownego wygenerowania danych przykładowych

Instalacja OpenCV:

- **Ubuntu / Debian:** `sudo apt install build-essential cmake libopencv-dev`
- **macOS (Homebrew):** `brew install cmake opencv`
- **Windows (vcpkg):** `vcpkg install opencv4` (przy konfiguracji CMake dodaj
  `-DCMAKE_TOOLCHAIN_FILE=<ścieżka_do_vcpkg>/scripts/buildsystems/vcpkg.cmake`)

## Jak zbudować projekt

W głównym folderze repozytorium:

```bash
cmake -S . -B build
cmake --build build --config Release
```

Plik wykonywalny pojawi się w `build/sgbm_point_cloud`
(na Windows: `build\Release\sgbm_point_cloud.exe`).

## Jak uruchomić program

```bash
./build/sgbm_point_cloud <folder_z_danymi> [opcje]
```

Przykład na dołączonych danych:

```bash
./build/sgbm_point_cloud data/synthetic --output output
```

### Parametry wiersza poleceń

| Parametr | Opis | Domyślnie |
|---|---|---|
| `<folder_z_danymi>` | folder z plikami wejściowymi (**wymagany**) | — |
| `--output <folder>` | folder, do którego zapisywane są wyniki | `output` |
| `--num-disparities <liczba>` | zakres przeszukiwanych dysparycji (zaokrąglany w górę do wielokrotności 16) | `ndisp` z `calib.txt` |
| `--block-size <liczba>` | rozmiar okna dopasowania SGBM (liczba nieparzysta, np. 3, 5, 7) | `5` |
| `--bad-threshold <liczba>` | próg błędu w pikselach, powyżej którego piksel uznawany jest za błędny | `2.0` |
| `--help` | wyświetla pomoc | — |

### Pliki wejściowe

Folder z danymi ma układ zgodny z zestawem **Middlebury Stereo**:

| Plik | Opis | Wymagany |
|---|---|---|
| `im0.png` | lewe zdjęcie (zrektyfikowane) | tak |
| `im1.png` | prawe zdjęcie (zrektyfikowane) | tak |
| `calib.txt` | parametry kamery (patrz niżej) | tak |
| `disp0.pfm` | referencyjna mapa dysparycji (dane do ewaluacji) | nie — bez niego ewaluacja jest pomijana |

Format `calib.txt` (program korzysta z `cam0`, `doffs`, `baseline`, `ndisp`):

```
cam0=[f 0 cx; 0 f cy; 0 0 1]
cam1=[f 0 cx; 0 f cy; 0 0 1]
doffs=0
baseline=100.0
width=640
height=480
ndisp=80
```

- `f` — ogniskowa w pikselach, `cx`, `cy` — środek obrazu,
- `doffs` — przesunięcie dysparycji między kamerami,
- `baseline` — odległość między kamerami (w tych jednostkach będą współrzędne chmury punktów, np. mm),
- `ndisp` — maksymalna spodziewana dysparycja.

### Pliki wyjściowe (w folderze `--output`)

| Plik | Opis |
|---|---|
| `disparity.png` | kolorowy podgląd mapy dysparycji (czerwony = blisko, niebieski = daleko, czarny = brak wyniku) |
| `point_cloud.ply` | chmura punktów 3D z kolorami (ASCII PLY) — do otwarcia np. w CloudCompare lub MeshLab |
| `evaluation.txt` | wyniki porównania z `disp0.pfm` (tylko gdy plik referencyjny istnieje) |

Współrzędne punktów liczone są ze wzorów:
`Z = baseline · f / (d + doffs)`, `X = (x − cx) · Z / f`, `Y = (y − cy) · Z / f`.

### Miary jakości (ewaluacja)

- **Pokrycie** — jaki % pikseli referencyjnych dostał wynik z SGBM,
- **MAE** — średni błąd bezwzględny dysparycji [px],
- **RMSE** — pierwiastek błędu średniokwadratowego [px],
- **Błędne piksele** — % porównanych pikseli z błędem większym niż `--bad-threshold`.

## Przykładowe dane wejściowe

W folderze `data/synthetic/` znajduje się syntetyczna para stereo 640×480 z dokładnie znaną
dysparycją (tło: 20 px, prostokąt: 40 px, koło: 60 px). Dane zostały wygenerowane skryptem:

```bash
python scripts/generate_synthetic_data.py
```

Przykładowy wynik działania programu na tych danych:

```
Obrazy: 640 x 480 px
SGBM: numDisparities = 80, blockSize = 5
Zapisano mape dysparycji: output/disparity.png
Zapisano chmure punktow (256451 punktow): output/point_cloud.ply
Ewaluacja (wzgledem disp0.pfm):
  Pokrycie: 83.4801 %
  MAE: 0.154478 px
  RMSE: 2.25749 px
  Bledne piksele (> 2 px): 0.512379 %
```

Brak wyników przy lewej krawędzi obrazu i obok obiektów jest naturalny — są to obszary
widoczne tylko na jednym zdjęciu (zasłonięcia).

### Własne dane / dane referencyjne z zajęć

Program przyjmuje dowolny folder w formacie Middlebury, np. zestawy z
[Middlebury Stereo 2014](https://vision.middlebury.edu/stereo/data/scenes2014/) — wystarczy
podać ścieżkę do folderu sceny. Dla dużych zdjęć warto użyć wersji o zmniejszonej
rozdzielczości (np. *quarter / half size* z MiddEval3), bo SGBM na pełnej rozdzielczości
działa wolno i zużywa dużo pamięci.

## Struktura repozytorium

```
.
├── CMakeLists.txt                  # konfiguracja budowania
├── README.md
├── data/synthetic/                 # przykładowe dane wejściowe
├── scripts/generate_synthetic_data.py
└── src/
    ├── main.cpp                    # argumenty wiersza poleceń, przebieg programu
    ├── calibration.hpp/.cpp        # wczytywanie calib.txt
    ├── disparity.hpp/.cpp          # SGBM (OpenCV) + podgląd mapy dysparycji
    ├── point_cloud.hpp/.cpp        # dysparycja -> chmura punktów, zapis PLY
    └── evaluation.hpp/.cpp         # odczyt PFM, porównanie z danymi referencyjnymi
```

## Zasady pisania kodu (coding guidelines)

Uzgodnione w zespole i stosowane w całym kodzie C++:

| Element | Styl | Przykład |
|---|---|---|
| typy (struct, class) | `PascalCase` | `CameraCalibration`, `SgbmParameters` |
| funkcje | `camelCase` | `computeDisparity()`, `readPfmFile()` |
| zmienne i pola struktur | `camelCase` | `leftImage`, `badPixelThreshold` |
| pliki źródłowe | `snake_case` | `point_cloud.cpp` |

- Nazwy zmiennych są **opisowe** (np. `referenceDisparity` zamiast `d2`) — długie nazwy są w porządku.
- Każdy moduł ma osobny plik nagłówkowy `.hpp` i plik źródłowy `.cpp`.
- Błędy (np. brak pliku) zgłaszane są wyjątkiem `std::runtime_error` i obsługiwane w `main`.
- Pomocniczy skrypt Python stosuje konwencję PEP 8 (`snake_case`).
