# Salata Ustaları ve Toptancı

Bu proje, **6 salata ustası** ile **1 toptancı** arasında POSIX thread'ler ve semaforlar kullanılarak senkronize edilen bir **salata üretim simülasyonudur**.

## Açıklama
- **Toptancı**: Dosyadan en az 10 satır okur, her satırda iki farklı malzeme (Y, T, L, S) vardır.
- **Ustalar**: Her ustanın kendine ait iki malzemesi vardır. Toptancıdan gelen iki malzeme **ustanın sahip olmadığı** ikiliyse, usta malzemeleri havuzdan alır, salatayı yapar ve teslim eder.
- **Malzemeler**:  
  - `Y` = yağ  
  - `T` = tuz  
  - `L` = limon  
  - `S` = sebze

## Kurulum ve Derleme
```bash
gcc -pthread -o program Grup4_salata.c
```

## Kullanım
```bash
./program -i instructions.txt
```

**instructions.txt** dosyası:
```
TS
YT
LS
YL
YS
LS
TL
YT
LS
YL
```

## Örnek Çıktı
```
usta1 yağ ve tuz için bekliyor.
...
toptancı yağ ve tuz teslim ediyor.
toptancı salatayı bekliyor.
usta6 yağ aldı.
usta6 tuz aldı.
usta6 salatayı hazırlıyor.
usta6 salatayı toptancıya teslim etti.
toptancı salatayı aldı ve satmaya gitti.
...
```

## Hatalar
- Eksik veya yanlış argüman → kullanım bilgisi yazdırılır.
- Satır sayısı < 10 → hata mesajı verilir ve çıkış yapılır.

## Yazarlar
- Muhammed Kumcu — 170422008
- Muhammed Cüneyt Eriş — 170421032
- MHD Abdu Azız Nwazı — 170422996

© 2025 BLM3010 Sistem Programlama Dönem Projesi
