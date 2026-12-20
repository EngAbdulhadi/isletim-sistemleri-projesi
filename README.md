# İşletim Sistemleri 2026 - Dönem Projesi

Üretici-Tüketici sistemi (pthread, mutex + semafor) ve kilitlenme (deadlock) tespit/kurtarma modülü. Dil: C.

## Derleme ve çalıştırma (Linux / WSL)

    make                                   # bin/ossim üretir
    make run CONFIG=configs/ornek.conf     # örnek yapılandırma (20 sn)
    ./bin/ossim configs/ornek.conf -l 2    # log seviyesi 2: kilit alma/bırakma da görünür
    ./bin/ossim configs/ornek.conf -t 5    # t: değerini geçersiz kıl (5 sn)
    make experiments                       # 5 deney (her biri 60 sn) -> logs/sonuclar.md
    bash scripts/run_experiments.sh 10     # deneyleri 10'ar sn çalıştır (hızlı deneme)
    make tsan                              # ThreadSanitizer ile derle (yarış durumu kontrolü)

Log seviyeleri: `-l 0` yalnızca kilitlenme raporları ve özet, `-l 1` (varsayılan) üretim/tüketim,
`-l 2` ek olarak mutex alma/bırakma ve bekleme olayları.

## Yapılandırma dosyası

    A[22]      A tamponu, kapasite 22          P1>A     P1 üreticisi A'ya üretir
    t:20       çalışma süresi (sn)             A>C1     C1 tüketicisi A'dan tüketir
    P1:2       P1 her 2 ms'de bir üretir       B>C3>A   C3, B'den tüketir ve A'ya üretir
    C1:2       C1 öğe başına 2 ms işlem yapar

İsteğe bağlı: `nested:1` (tüketici-üretici, giriş kilidini tutarak çıkışa yazar: Deney 3'teki yapay
kilitlenme), `recover:1` (kilitlenmede kurban geri alınır), `detect:N` (denetim aralığı ms, 0 = kapalı).

## Mimari

| Dosya | Görev |
|---|---|
| `src/config.c/h` | Yapılandırma ayrıştırıcısı (3 geçişli, sıradan bağımsız) |
| `src/buffer.c/h` | Sınırlı tampon: dairesel dizi + mutex + `empty`/`full` semaforları |
| `src/sync.c/h` | Zaman aşımlı mutex/semafor sarmalayıcıları; bekleme olaylarını deadlock modülüne bildirir |
| `src/producer.c`, `src/consumer.c` | Üretici ve tüketici (tüketici-üretici dahil) thread'leri |
| `src/deadlock.c/h` | Bekleme grafiği ile kilitlenme tespiti, döngü bulma, kaynak çekişmesi raporu, kurtarma |
| `src/stats.c/h` | Verim, ortalama bekleme, bloke süreleri, CPU, kilitlenme sıklığı |
| `src/common/utils.c/h` | Zaman, uyku, seviyeli loglama |
| `configs/` | Örnek yapılandırma ve 5 deneyin yapılandırması |

### Senkronizasyon
- Her tamponun bir mutex'i (kritik bölge) ve iki semaforu vardır: `empty` (boş yer), `full` (dolu yer).
- `buffer_put`: `sem_wait(empty)` -> `lock` -> ekle -> `unlock` -> `sem_post(full)`. `buffer_get` simetriktir.
- Tüm beklemeler 50 ms'lik zaman aşımlı döngülerdir; program bitince veya kurban seçilince thread'ler çıkabilir.

### Kilitlenme tespiti
Bekleme grafiğinde bir thread: kilit bekliyorsa kilit sahibine, dolu tamponda yer bekliyorsa o tamponun
tüketicilerine, boş tamponda veri bekliyorsa o tamponun üreticilerine bağlıdır. Bloke thread kümesinden,
ilerleyebilecek bir thread'e bağlı olanlar sırayla çıkarılır; kalan küme kilitlenmiştir. Yanlış alarmı
önlemek için aynı küme (aynı bekleme numaralarıyla) iki denetimde art arda görülmelidir. Rapor: bloke
thread'ler, döngüsel bekleme, kaynak çekişmesi. `recover:1` ise bir kurban seçilir, işlemi iptal edilir.

## Çıktı
Çalışma sonunda thread ve tampon tabloları ile makine tarafından okunabilir bir `SUMMARY` satırı yazılır.
Teslim için çıktıyı kaydedin: `./bin/ossim configs/ornek.conf | tee docs/ornek_cikti.txt`
