# Step By Step Playbook

Dokumen ini adalah simulasi dunia kecil untuk mencoba semua fitur OrderBook_v3 secara praktis.

Bayangkan ada 10 orang sedang berdagang satu instrumen bernama `ACME`:

- Ari: pembeli sabar
- Bima: pembeli yang sering ubah order
- Citra: penjual di harga tinggi
- Dewi: penjual di harga lebih murah
- Eka: market taker
- Farah: market maker kecil
- Gita: trader agresif
- Hadi: trader yang sering cancel
- Indra: risk tester
- Joko: operator exchange

Harga memakai integer tick. Kalau tertulis `10005`, artinya harga 10005 tick, bukan float.

## Cara Pakai

Build dulu:

```bash
cmake --build cmake-build-debug
```

Masuk interactive mode:

```bash
./cmake-build-debug/OrderBook_v3
```

Lalu ikuti command di bagian "Sesi Interactive". Semua baris yang diawali `#` boleh ikut ditempel, karena parser akan menganggapnya komentar.

Kalau ingin menjalankan script lengkap tanpa mengetik satu per satu:

```bash
./cmake-build-debug/OrderBook_v3 file examples/stepbystep_orders.txt
```

Untuk replay dengan sequence number, timestamp, gap detection, dan market-data-style command:

```bash
./cmake-build-debug/OrderBook_v3 replay examples/stepbystep_replay_gap.txt
```

## Yang Akan Dicoba

Playbook ini menyentuh fitur yang bisa kamu lihat dari program:

- `HELP`
- empty book handling
- `LIMIT`
- `ADD` alias untuk `LIMIT`
- `MARKET`
- `IOC`
- `FOK`
- `CANCEL`
- `DELETE` alias untuk `CANCEL`
- `MODIFY`
- `REPLACE` alias untuk `MODIFY`
- duplicate order ID rejection
- unknown cancel rejection
- unknown modify rejection
- invalid price rejection
- invalid quantity rejection
- notional too large rejection
- position limit rejection
- partial fill
- full fill
- price priority
- time priority
- trade report
- execution report
- `PRINT`
- `PRINT_L3`
- `SNAPSHOT`
- `CHECK`
- `CLEAR`
- `EXIT`
- `SEQ` replay prefix
- `MD` market-data-style replay prefix
- gap detection
- file mode
- replay mode
- demo mode
- test mode
- fuzz mode
- benchmark mode
- strategy mode
- position/PnL output dari strategy mode

## Sesi Interactive

### 1. Operator membuka bursa

Joko mulai dari book kosong.

```text
HELP
PRINT
CHECK
```

Yang perlu kamu rasakan:

- `HELP` menunjukkan semua command.
- `PRINT` pada book kosong mencetak `(one-sided or empty)`.
- `CHECK` memastikan state kosong tetap valid.

### 2. Market order masuk saat book kosong

Eka mencoba langsung beli, tetapi belum ada penjual.

```text
MARKET 11 B 2
PRINT
CHECK
```

Yang terjadi:

- Market buy tidak punya lawan.
- Tidak ada order yang resting.
- Sisa market order dibuang karena market order tidak masuk book.

### 3. Unknown order rejection

Hadi mencoba cancel dan modify order yang tidak ada.

```text
CANCEL 9999
MODIFY 9998 1
CHECK
```

Yang terjadi:

- Dua command ini ditolak dengan `ORDER_NOT_FOUND`.
- Book tetap sehat.

### 4. Sepuluh trader membangun pasar awal

Citra dan Dewi memasang ask. Ari dan Bima memasang bid.

```text
LIMIT 101 S 10010 10
LIMIT 102 S 10005 5
LIMIT 103 B 9995 7
LIMIT 104 B 9990 6
PRINT
PRINT_L3
SNAPSHOT
CHECK
```

Yang perlu kamu lihat:

- Ask termurah adalah `10005`.
- Bid tertinggi adalah `9995`.
- Spread adalah `10005 - 9995 = 10`.
- `PRINT_L3` memperlihatkan order individual, bukan cuma total quantity.
- `SNAPSHOT` memberi ringkasan bid dan ask.

### 5. Risk manager menolak order buruk

Indra menguji risk check.

```text
LIMIT 101 S 10020 3
LIMIT 105 S 0 1
LIMIT 106 B 10000 0
LIMIT 107 B 10000000 10000
CHECK
```

Yang terjadi:

- `LIMIT 101 ...` ditolak karena duplicate active order ID.
- Harga `0` ditolak sebagai invalid price.
- Quantity `0` ditolak sebagai invalid quantity.
- `10000000 * 10000` terlalu besar untuk default max notional.

### 6. Market buy memakan ask termurah dulu

Eka membeli agresif sebanyak 12.

```text
MARKET 201 B 12
PRINT
SNAPSHOT
CHECK
```

Yang terjadi:

- Eka membeli `5 @ 10005` dari Dewi.
- Lalu membeli `7 @ 10010` dari Citra.
- Ini menunjukkan price priority: ask termurah dimakan dulu.
- Sisa Citra di `10010` masih ada `3`.

### 7. Modify, cancel, dan market-data aliases

Bima cancel order. Farah mencoba alias market-data-style.

```text
MODIFY 103 4
CANCEL 104
ADD 108 B 9998 5
REPLACE 108 3
DELETE 108
PRINT_L3
CHECK
```

Yang terjadi:

- Ari mengubah quantity order `103` dari `7` menjadi `4`.
- Bima membatalkan order `104`.
- `ADD` sama dengan `LIMIT`.
- `REPLACE` sama dengan `MODIFY`.
- `DELETE` sama dengan `CANCEL`.

### 8. Limit order crossing dan partial fill

Gita memasang buy limit yang cukup tinggi untuk menabrak ask.

```text
LIMIT 202 B 10010 5
PRINT
CHECK
```

Yang terjadi:

- Gita membeli sisa `3 @ 10010`.
- Karena order Gita qty `5`, sisa `2` masuk ke bid book di harga `10010`.
- Ini menunjukkan partial fill pada incoming limit order.

### 9. Market sell memakan bid tertinggi dulu

Dewi menjual agresif.

```text
LIMIT 203 B 10000 8
MARKET 204 S 6
PRINT
CHECK
```

Yang terjadi:

- Market sell memakan bid tertinggi dulu.
- Pertama `2 @ 10010` dari order Gita.
- Lalu `4 @ 10000` dari order baru.
- Ini menunjukkan best bid priority.

### 10. IOC: isi sekarang, sisa batal

Citra menyediakan ask kecil, lalu Eka mengirim IOC buy lebih besar.

```text
LIMIT 206 S 10003 4
IOC 207 B 10003 7
PRINT
CHECK
```

Yang terjadi:

- IOC membeli `4 @ 10003`.
- Sisa `3` langsung dibatalkan.
- Tidak ada sisa order IOC yang resting di book.

### 11. FOK gagal lalu FOK berhasil

Indra mencoba FOK yang liquidity-nya tidak cukup, lalu mencoba lagi dengan harga yang cukup.

```text
LIMIT 208 S 10008 3
LIMIT 209 S 10009 3
FOK 210 B 10008 5
FOK 211 B 10009 6
PRINT
CHECK
```

Yang terjadi:

- `FOK 210` gagal karena di harga `10008` hanya tersedia qty `3`, bukan `5`.
- `FOK 211` berhasil karena bisa mengambil `3 @ 10008` dan `3 @ 10009`.
- FOK gagal tidak mengubah book.
- FOK berhasil mengisi penuh atau tidak sama sekali.

### 12. Time priority pada harga yang sama

Ari dan Hadi sama-sama bid di harga `10002`. Yang masuk duluan harus diprioritaskan.

```text
LIMIT 212 B 10002 2
LIMIT 213 B 10002 2
MARKET 214 S 2
CANCEL 213
PRINT_L3
CHECK
```

Yang terjadi:

- Market sell qty `2` mengambil order `212` dulu.
- Order `213` masih ada karena masuk belakangan.
- `CANCEL 213` harus berhasil.
- Ini menunjukkan time priority.

### 13. Clear book

Joko menutup sesi dan membersihkan book.

```text
CLEAR
PRINT
CHECK
```

Yang terjadi:

- Semua order, price level, position internal, dan trade counter dibersihkan.
- `PRINT` kembali menunjukkan empty book.

### 14. Position limit rejection

Bagian ini sengaja agak panjang. Tujuannya membuat net position mencapai batas default `100000`, lalu mencoba buy lagi supaya risk manager menolak dengan `POSITION_LIMIT_EXCEEDED`.

```text
LIMIT 8001 S 11000 10000
MARKET 8101 B 10000
LIMIT 8002 S 11000 10000
MARKET 8102 B 10000
LIMIT 8003 S 11000 10000
MARKET 8103 B 10000
LIMIT 8004 S 11000 10000
MARKET 8104 B 10000
LIMIT 8005 S 11000 10000
MARKET 8105 B 10000
LIMIT 8006 S 11000 10000
MARKET 8106 B 10000
LIMIT 8007 S 11000 10000
MARKET 8107 B 10000
LIMIT 8008 S 11000 10000
MARKET 8108 B 10000
LIMIT 8009 S 11000 10000
MARKET 8109 B 10000
LIMIT 8010 S 11000 10000
MARKET 8110 B 10000
LIMIT 8201 B 9000 1
CLEAR
PRINT
CHECK
EXIT
```

Yang terjadi:

- Sepuluh market buy masing-masing qty `10000` membuat net position internal menjadi `100000`.
- Buy berikutnya qty `1` ditolak karena melewati max position.
- `CLEAR` mereset state.

## Sesi Replay Dengan Sequence Number

Replay bukan hanya membaca command. Replay juga menjaga sequence input. Jika ada sequence lompat, program mencetak `GAP_DETECTED`.

Jalankan:

```bash
./cmake-build-debug/OrderBook_v3 replay examples/stepbystep_replay_gap.txt
```

Isi file tersebut memakai dua gaya:

```text
SEQ 1 100 LIMIT 401 B 10000 10
SEQ 3 120 LIMIT 402 S 10005 5
MD 4 140 ADD 403 S 10006 4
MD 5 160 REPLACE 401 7
MD 6 180 ADD 404 B 10005 6
MD 7 200 DELETE 403
SNAPSHOT
PRINT_L3
CHECK
```

Yang perlu kamu lihat:

- Ada gap dari sequence `1` ke `3`, jadi muncul `GAP_DETECTED expected=2 got=3`.
- `SEQ` memakai command biasa.
- `MD` memakai market-data-style alias.
- `ADD`, `REPLACE`, dan `DELETE` dipetakan ke command engine.

## Mode Program Lain

Setelah selesai dengan interactive dan replay, jalankan mode lain supaya semua fitur terasa.

### Demo

```bash
./cmake-build-debug/OrderBook_v3 demo
```

Demo menjalankan skenario bawaan: add, match, market, cancel, IOC, FOK, modify, L3, snapshot, dan invariant check.

### Test

```bash
./cmake-build-debug/OrderBook_v3 test
```

Mode ini menjalankan manual test suite. Target sehatnya:

```text
50/50 passed
```

### Fuzz

```bash
./cmake-build-debug/OrderBook_v3 fuzz 10000 42
```

Fuzz mengirim random deterministic events. Target sehatnya:

```text
invariants=OK
```

### Benchmark

```bash
./cmake-build-debug/OrderBook_v3 bench 10000
```

Benchmark menunjukkan throughput:

```text
events_per_s=...
trades=...
invariants=OK
```

Ini bukan latency benchmark production. Ini latihan awareness terhadap throughput dan invariant setelah banyak event.

### File Mode

```bash
./cmake-build-debug/OrderBook_v3 file examples/stepbystep_orders.txt
```

Ini menjalankan sesi interactive di atas dari file.

### Strategy Mode

```bash
./cmake-build-debug/OrderBook_v3 strategy 1000
```

Mode ini menjalankan simple market maker di synthetic market.

Yang perlu kamu lihat:

- Market maker membuat quote buy dan sell.
- Ada synthetic market flow yang memakan quote.
- Program mencetak `POSITION net_qty=... realized_pnl=... avg_cost=...`.
- Ini cara termudah melihat position tracker dan realized PnL dari luar.

## Ringkasan Cerita

Dunia kecil ini dibangun seperti exchange sederhana:

1. Joko membuka book kosong.
2. Trader memasang limit order.
3. Book membentuk bid, ask, spread, dan mid.
4. Market order mengambil liquidity terbaik.
5. Limit crossing bisa partial fill lalu resting.
6. IOC mengambil yang tersedia lalu membatalkan sisa.
7. FOK hanya jalan jika bisa full fill.
8. Cancel dan modify memakai order ID.
9. Duplicate ID dan order buruk ditolak risk manager.
10. Invariant checker memastikan book tetap sehat.
11. Replay memberi sequence dan timestamp.
12. Gap detection menemukan sequence yang hilang.
13. Strategy mode menunjukkan position dan PnL sederhana.
14. Benchmark dan fuzz menguji engine dalam skala lebih besar.
15. Clear menghapus dunia dan kembali ke book kosong.

Kalau semua bagian ini sudah kamu jalankan, kamu sudah mencoba seluruh permukaan fitur utama OrderBook_v3.
