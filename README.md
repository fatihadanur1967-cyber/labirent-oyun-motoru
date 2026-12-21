
# Labirent Oyun Motoru

Raylib tabanlı, C dilinde geliştirilmiş 10 seviyeli bir labirent oyunu ve algoritma gösterim motoru. Oyun hem temel veri yapıları ve grafik algoritmalarını hem de kullanıcı dostu 2D görsel arayüzü tek bir proje içinde sunar.

## Özellikler

- Kullanıcı giriş/kayıt sistemi
- 10 farklı zorluk seviyesi ve tema
- Kruskal algoritması ile rastgele labirent üretimi
- Union-Find (Disjoint Set) veri yapısı
- BFS ile en az adım rotası
- A* ile maliyete dayalı rota
- Dinamik duvar ekleme/kaldırma ve zemin maliyeti değiştirme
- WASD / ok tuşlarıyla manuel oynama
- Undo ve Redo desteği
- Anahtar toplama mekanikleri
- Seviye ve genel skor tabloları
- AVL ağacı, Trie, Merge Sort ve Quick Sort
- Algoritma karmaşıklık tablosu
- 20x20, 50x50 ve 100x100 boyutlarında performans testi

## Ekranlar

| Ekran | Açıklama |
|---|---|
| Giriş | Kullanıcı adı ve şifreyle oturum açma veya kayıt oluşturma |
| Seviye seçimi | 10 seviyeden açılanları seçme |
| Oyun | Manuel kontrol, anahtar toplama, duvar etkileşimi ve algoritma butonları |
| Skor tablosu | Oynanış ve algoritma skorlarını görüntüleme |
| Karmaşıklık | Veri yapıları ve algoritmaların zaman/alan karmaşıklıkları |
| Yönetici modu | Haritada duvar ekleme/kaldırma ve zemin maliyeti düzenleme |

## Gereksinimler

- Windows
- GCC derleyicisi
- Raylib kütüphanesi
- OpenGL
- GDI32
- WinMM

Raylib bağlantı dosyaları projedeki `lib/libraylib.a` ve başlık dosyaları `include/raylib.h` altında bulunur.

## Derleme

VS Code görevleri hazır olarak tanımlıdır:

1. Depoyu VS Code içinde açın.
2. Terminal menüsünden **Run Build Task** seçeneğini açın.
3. Varsayılan görev olarak **Labirent GUI Derle** kullanılır.

Terminal üzerinden derlemek için proje kök dizininde çalıştırın:

```powershell
gcc -g src/*.c -Iinclude -Llib -lraylib -lopengl32 -lgdi32 -lwinmm "-Wl,--stack,16777216" -mwindows -o labirent.exe
```

Derleme tamamlandıktan sonra:

```powershell
.\labirent.exe
```

## Oynanış Kontrolleri

| Tuş | İşlev |
|---|---|
| `W` veya `Yukarı Ok` | Yukarı hareket |
| `S` veya `Aşağı Ok` | Aşağı hareket |
| `A` veya `Sol Ok` | Sola hareket |
| `D` veya `Sağ Ok` | Sağa hareket |
| `Z` | Son hamleyi geri al |
| `Y` | Geri alınan hamleyi tekrar uygula |
| `F11` | Tam ekranı aç/kapat |
| `Esc` | Uygulamadan çık |

Oyun ekranında ayrıca BFS ve A* butonları bulunur. BFS en az adım sayısını hedefler; A* zemin maliyetlerini hesaba katarak en düşük maliyetli rotayı bulur.

## Yönetici Hesabı

Varsayılan yönetici bilgileri:

```text
Kullanıcı adı: admin
Şifre: admin123
```

Yönetici olarak giriş yaptıktan sonra `F2` tuşu dinamik harita düzenleme modunu açar. Bu modda duvar ekleyebilir, duvar kaldırabilir ve geçilebilir hücrelere zemin maliyeti verebilirsiniz.

> Üretim ortamında varsayılan yönetici şifresini değiştirmek önemlidir. Şifreler `data/kullanicilar.csv` dosyasında düz metin olarak saklanır.

## Veri Dosyaları

| Dosya | İçerik |
|---|---|
| `data/kullanicilar.csv` | Kullanıcı adı ve şifreleri |
| `data/ornek_harita.csv` | Örnek sayısal harita |
| `data/gui_harita.csv` | GUI için harita verisi |
| `data/skorlar.csv` | Genel oyun ve algoritma skorları |
| `data/skorlar.json` | JSON biçimindeki genel skorlar |
| `data/seviye_skorlari.csv` | Seviye bazlı oyun skorları |

## Harita Formatı

Haritalar virgülle ayrılmış sayısal hücrelerden oluşur:

| Değer | Anlam |
|---|---|
| `0` | Geçilebilir yol |
| `1` | Duvar |
| `2` | Başlangıç |
| `3` | Hedef |
| `4` | Çözüm rotası |

Örnek:

```csv
1,1,1,1,1,1,1
1,2,0,0,1,0,1
1,1,1,0,1,0,1
1,0,0,0,0,0,1
1,0,1,1,1,0,1
1,0,0,0,1,3,1
1,1,1,1,1,1,1
```

## Kullanılan Veri Yapıları ve Algoritmalar

- **Union-Find:** Rastgele labirentte odaları ve çıkış yollarını birleştirir.
- **Queue:** BFS aramasında keşif sırasını tutar.
- **Min-Heap:** A* algoritmasının en düşük tahmini maliyetli düğümünü seçer.
- **Stack:** Manuel oynama modunda Undo/Redo işlemlerini sağlar.
- **AVL Ağacı:** Skorları adım sayısına göre dengeli biçimde saklar ve arar.
- **Trie:** Oyuncu adı ön ekleriyle arama yapar.
- **Merge Sort / Quick Sort:** Skorları adım sayısı veya süreye göre sıralar.
- **Binary Search:** Sıralı adım skorlarında hedef araması yapar.
- **Kruskal:** Rastgele, döngüsüz bir labirent ağı oluşturur.

## Proje Yapısı

```text
labirent-oyun-motoru/
├── src/
│   ├── main.c            # Başlangıç akışı ve konsol menüsü
│   ├── gui_renderer.c    # Raylib arayüzü, seviyeler ve oyun ekranları
│   ├── maze_graph.c      # Kruskal, Union-Find, BFS ve A*
│   ├── algo_engine.c     # AVL, Trie, sıralama ve karmaşıklık analizleri
│   └── io_manager.c      # CSV/JSON giriş-çıkışı ve manuel oyun
├── include/
│   ├── maze_graph.h
│   ├── algo_engine.h
│   ├── io_manager.h
│   ├── gui_renderer.h
│   └── raylib.h
├── data/                 # Harita, kullanıcı ve skor dosyaları
├── lib/libraylib.a       # Windows Raylib statik kütüphanesi
└── .vscode/tasks.json    # VS Code derleme görevi
```

## Performans Testleri

Grafik modülündeki performans benchmark'ı aşağıdaki boyutları kullanır:

- 20x20
- 50x50
- 100x100

Her boyutta labirent üretimi 10 kez tekrarlanır ve Kruskal, BFS ve A* sürelerinin ortalamaları ölçülür.
