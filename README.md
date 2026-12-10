# Isletim Sistemleri 2026 - Donem Projesi

Uretici-Tuketici sistemi (pthread, mutex/semafor) + kilitlenme (deadlock) tespiti. Dil: C.

## Derleme ve calistirma
    make
    make run CONFIG=configs/example.conf

## Gorev dagilimi
| Kisi | Alan | Dosyalar |
|---|---|---|
| 1 | Tampon + senkronizasyon | src/buffer.c/h |
| 2 | Thread'ler + config + main + Makefile | src/producer.c, consumer.c, config.c/h, main.c, common/ |
| 3 | Deadlock tespiti + deneyler | src/deadlock.c/h, configs/ (deney dosyalari) |

## Kurallar
- Yorum satirlari Turkce olacak.
- Her uye en az 1 commit atmali. Kendi dalinda calisip main'e PR acin.
- Arayuzleri (.h) degistirecekseniz once ekibe haber verin.
