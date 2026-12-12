# SGBM Point Cloud

Projekt zaliczeniowy z przedmiotu C++ (IGP 2026), temat 5: Semi-global block matching.

Program generuje chmurę punktów z pary zdjęć stereo. Mapa dysparycji liczona jest metodą Semi-Global Block Matching z biblioteki OpenCV (`cv::StereoSGBM`), a następnie przeliczana na współrzędne 3D. Jeśli w danych wejściowych jest referencyjna mapa dysparycji, program porównuje z nią wynik.

## Autorzy

- Laura Wojtyla: konfiguracja projektu, program główny
- Natalia Kadłuczka: kalibracja kamery, mapa dysparycji (SGBM), chmura punktów
- Katarzyna Drożdż: ewaluacja wyników, przykładowe dane

## Wymagania

- kompilator z obsługą C++23 (np. GCC 11+, Visual Studio 2022)
- CMake 3.20 lub nowszy
- OpenCV 4.x

Instalacja OpenCV:

- Ubuntu: `sudo apt install build-essential cmake libopencv-dev`
- macOS: `brew install cmake opencv`
- Windows: `vcpkg install opencv4`, a przy konfiguracji CMake dodatkowo `-DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake`

## Budowanie

```bash
cmake -S . -B build
cmake --build build --config Release
```

Plik wykonywalny: `build/sgbm_point_cloud` (Windows: `build\Release\sgbm_point_cloud.exe`).

## Uruchomienie

```bash
./build/sgbm_point_cloud <folder_z_danymi> [opcje]
```

Przykład:

```bash
./build/sgbm_point_cloud data/synthetic --output output
```

### Parametry

| Parametr | Opis | Domyślnie |
|---|---|---|
| `<folder_z_danymi>` | folder z plikami wejściowymi (wymagany) | |
| `--output <folder>` | folder na wyniki | `output` |
| `--num-disparities <liczba>` | zakres dysparycji, zaokrąglany w górę do wielokrotności 16 | `ndisp` z `calib.txt` |
| `--block-size <liczba>` | rozmiar okna SGBM (liczba nieparzysta) | `5` |
| `--bad-threshold <liczba>` | próg błędu w pikselach używany w ewaluacji | `2.0` |
| `--help` | wyświetla pomoc | |

### Dane wejściowe

Folder z danymi ma strukturę jak w zbiorze Middlebury Stereo:

| Plik | Opis |
|---|---|
| `im0.png` | lewe zdjęcie (po rektyfikacji) |
| `im1.png` | prawe zdjęcie (po rektyfikacji) |
| `calib.txt` | parametry kamery |
| `disp0.pfm` | referencyjna mapa dysparycji (opcjonalnie, bez niej ewaluacja jest pomijana) |

Przykładowy `calib.txt`:

```
cam0=[500 0 320; 0 500 240; 0 0 1]
cam1=[500 0 320; 0 500 240; 0 0 1]
doffs=0
baseline=100.0
width=640
height=480
ndisp=80
```

Program korzysta z pól `cam0` (ogniskowa i środek obrazu), `doffs`, `baseline` i `ndisp`.

### Wyniki

W folderze podanym w `--output` zapisywane są:

- `disparity.png` - podgląd mapy dysparycji w kolorach (czarny oznacza brak dopasowania)
- `point_cloud.ply` - chmura punktów z kolorami (można otworzyć np. w CloudCompare lub MeshLab)
- `evaluation.txt` - wyniki porównania z `disp0.pfm`: pokrycie, MAE, RMSE i procent pikseli z błędem większym niż próg

Współrzędne punktów: `Z = baseline * f / (d + doffs)`, `X = (x - cx) * Z / f`, `Y = (y - cy) * Z / f`.

## Przykładowe dane

`data/synthetic/` zawiera syntetyczną parę stereo 640x480 ze znaną dysparycją (tło 20 px, prostokąt 40 px, koło 60 px). Dane zostały wygenerowane skryptem `scripts/generate_synthetic_data.py` (wymaga `numpy` i `opencv-python`).

Wynik dla tych danych:

```
images: 640 x 480 px
sgbm: numDisparities = 80, blockSize = 5
saved disparity map: output/disparity.png
saved point cloud (256451 points): output/point_cloud.ply
evaluation against disp0.pfm:
  coverage: 83.4801 %
  MAE: 0.154478 px
  RMSE: 2.25749 px
  bad pixels (> 2 px): 0.512379 %
saved report: output/evaluation.txt
```

Program można też uruchomić na scenach ze zbioru [Middlebury 2014](https://vision.middlebury.edu/stereo/data/scenes2014/), podając ścieżkę do folderu sceny.
