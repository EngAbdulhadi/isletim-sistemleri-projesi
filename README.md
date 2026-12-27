# isletim sistemleri 2026 projesi

pthread mutex ve semafor kullanan uretici tuketici simulasyonu ve deadlock tespit kurtarma kodu c ile yazildi

## derleme ve calistirma

    make                                   # bin/ossim olusturuyor
    make run CONFIG=configs/ornek.conf     # ornek config 20 sn calisiyor
    ./bin/ossim configs/ornek.conf -l 2    # log seviyesi 2 kilit olaylari da cikiyor
    ./bin/ossim configs/ornek.conf -t 5    # sureyi 5 sn yapiyor
    make experiments                       # 5 deneyi 60 sn calistiriyor
    bash scripts/run_experiments.sh 10     # hizli test 10 sn
    make tsan                              # thread sanitizer ile derliyor

log seviyeleri `-l 0` sadece deadlock ve ozet `-l 1` uretim tuketim `-l 2` kilit ve bekleme olaylari

## config dosyasi

    A[22]      A tamponu kapasite 22           P1>A     P1 ureticisi A ya uretiyor
    t:20       calisma suresi sn               A>C1     C1 tuketicisi A dan tuketiyor
    P1:2       P1 her 2 ms de uretiyor         B>C3>A   C3 B den alip A ya uretiyor
    C1:2       C1 her ogeyi 2 ms isliyor

ek ayarlar `nested:1` giris kilidini tutarak cikisa yaziyor `recover:1` deadlock olunca kurban iptal ediyor `detect:N` kontrol suresi ms 0 kapali

## dosyalar

| dosya | ne yapiyor |
|---|---|
| `src/config.c/h` | config okuyucu 3 geciste okuyor sira fark etmiyor |
| `src/buffer.c/h` | sinirli tampon dairesel dizi mutex ve empty full semaforlari |
| `src/sync.c/h` | 50 ms zaman asimli mutex ve semafor sarmalayici |
| `src/producer.c`, `src/consumer.c` | uretici ve tuketici threadleri |
| `src/deadlock.c/h` | wait for graph deadlock tespiti dongu bulma ve kurtarma |
| `src/stats.c/h` | verim bekleme suresi cpu ve deadlock istatistikleri |
| `src/common/utils.c/h` | zaman uyku ve log fonksiyonlari |
| `configs/` | ornek config ve 5 deney dosyasi |

### senkronizasyon
- her tampondan 1 mutex ve `empty` `full` semaforlari var
- ekleme `sem_wait(empty)` -> `lock` -> ekle -> `unlock` -> `sem_post(full)` cikarma tersi
- beklemeler 50 ms de bir kontrol ediliyor boylece program bitince ya da kurban secilince thread cikabiliyor

### deadlock tespiti
bekleme grafiginde kilit bekleyen thread kilit sahibine yer bekleyen tuketicilere veri bekleyen ureticilere baglaniyor ilerleyebilenler cikariliyor kalanlar kilitlenmis oluyor yanlis alarm olmasin diye ayni durum iki kez ust uste gorulmeli `recover:1` aciksa kurban secilip islemi iptal ediliyor

## cikti
program bitince tablolar ve `SUMMARY` satiri yaziliyor kaydetmek icin:
`./bin/ossim configs/ornek.conf | tee docs/ornek_cikti.txt`