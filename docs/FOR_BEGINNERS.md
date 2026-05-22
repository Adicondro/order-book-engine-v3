# For Beginners: Memahami Order Book dan Matching Engine

Dokumen ini ditulis untuk pembaca yang belum familiar dengan trading system, exchange, order book, atau HFT. Tujuannya bukan membuat kamu langsung menjadi quant trader, tetapi membuat kamu paham apa yang sedang disimulasikan oleh project ini dan kenapa struktur seperti ini penting.

## Gambaran Paling Sederhana

Bayangkan ada pasar buah.

Di pasar itu ada orang yang ingin membeli apel dan ada orang yang ingin menjual apel.

Pembeli berkata:

```text
Saya mau beli 10 apel, tapi paling mahal 100 rupiah per apel.
```

Penjual berkata:

```text
Saya mau jual 5 apel, tapi paling murah 105 rupiah per apel.
```

Selama harga pembeli belum cocok dengan harga penjual, transaksi belum terjadi.

Order book adalah daftar semua niat beli dan niat jual yang belum match.

Matching engine adalah mesin yang melihat daftar itu dan memutuskan:

```text
Apakah ada pembeli dan penjual yang harganya cocok?
Kalau cocok, siapa yang dapat transaksi dulu?
Berapa quantity yang berhasil ditransaksikan?
Sisa order-nya masih masuk book atau dibatalkan?
```

Project ini mensimulasikan hal tersebut, tetapi untuk market elektronik seperti saham, crypto, futures, atau instrumen finansial lain.

## Order Book Itu Apa?

Order book adalah buku antrean order.

Di satu sisi ada pembeli. Ini disebut bid side.

Di sisi lain ada penjual. Ini disebut ask side.

Contoh sederhana:

```text
ASK 10100 qty=5
ASK 10050 qty=10
ASK 10010 qty=3
----------------
BID 10000 qty=7
BID  9990 qty=8
BID  9980 qty=20
```

Artinya:

- Ada orang yang mau jual di harga `10100`, quantity `5`.
- Ada orang yang mau jual di harga `10050`, quantity `10`.
- Ada orang yang mau jual di harga `10010`, quantity `3`.
- Ada orang yang mau beli di harga `10000`, quantity `7`.
- Ada orang yang mau beli di harga `9990`, quantity `8`.
- Ada orang yang mau beli di harga `9980`, quantity `20`.

Transaksi belum terjadi karena pembeli tertinggi masih `10000`, sementara penjual termurah masih `10010`.

Pembeli belum mau bayar semahal yang diminta penjual.

Penjual belum mau menjual semurah yang ditawar pembeli.

## Bid dan Ask

Bid adalah harga beli.

Ask adalah harga jual.

Best bid adalah harga beli tertinggi.

Best ask adalah harga jual terendah.

Contoh:

```text
ASK 10010 qty=3
---------------
BID 10000 qty=7
```

Best bid adalah `10000`.

Best ask adalah `10010`.

Kenapa best bid dan best ask penting?

Karena ini harga paling dekat untuk terjadi transaksi.

## Spread

Spread adalah jarak antara best ask dan best bid.

Rumus:

```text
spread = best ask - best bid
```

Contoh:

```text
best bid = 10000
best ask = 10010
spread   = 10
```

Spread kecil berarti pembeli dan penjual hampir sepakat.

Spread besar berarti jarak harga beli dan jual masih jauh.

Dalam trading nyata, spread adalah salah satu sumber peluang dan biaya. Market maker biasanya mencoba membeli di bid dan menjual di ask.

## Mid Price

Mid price adalah harga tengah antara best bid dan best ask.

Rumus:

```text
mid = (best bid + best ask) / 2
```

Contoh:

```text
best bid = 10000
best ask = 10010
mid      = 10005
```

Di project ini, mid price dihitung dalam integer tick.

## Tick Itu Apa?

Tick adalah satuan harga terkecil.

Project ini tidak memakai `double` untuk harga karena floating point bisa menyebabkan masalah presisi.

Contoh masalah floating point:

```text
0.1 + 0.2 kadang tidak persis menjadi 0.3 di komputer
```

Untuk trading system, kesalahan kecil seperti itu tidak ideal.

Maka harga disimpan sebagai integer.

Contoh:

```text
10005
```

Angka itu bisa berarti:

- 10005 tick
- atau 100.05 jika 1 tick = 0.01

Tergantung aturan market yang disimulasikan.

## Order Itu Apa?

Order adalah instruksi untuk membeli atau menjual.

Contoh command:

```text
LIMIT 1 B 10000 10
```

Artinya:

- `LIMIT`: jenis order
- `1`: order ID
- `B`: buy
- `10000`: harga
- `10`: quantity

Kalimat awamnya:

```text
Order nomor 1 ingin membeli 10 unit dengan harga maksimum 10000.
```

Contoh sell:

```text
LIMIT 2 S 10005 5
```

Artinya:

```text
Order nomor 2 ingin menjual 5 unit dengan harga minimum 10005.
```

## Matching Engine Itu Apa?

Matching engine adalah bagian yang mencocokkan order beli dan jual.

Bayangkan matching engine seperti petugas pasar yang sangat disiplin.

Petugas ini melihat semua pembeli dan penjual, lalu berkata:

```text
Pembeli ini mau beli di 10005.
Penjual ini mau jual di 10005.
Harga cocok.
Maka transaksi terjadi.
```

Matching engine harus menjawab beberapa pertanyaan:

- Apakah harga buy cukup tinggi untuk membeli dari sell?
- Apakah harga sell cukup rendah untuk dijual ke buy?
- Kalau banyak order di harga sama, siapa duluan?
- Kalau quantity tidak sama, apakah sebagian order tersisa?
- Setelah transaksi, order mana yang harus dihapus dari book?
- Apakah invariant book masih sehat?

Di exchange nyata, matching engine adalah komponen yang sangat penting. Semua order masuk ke engine ini.

## Price-Time Priority

Project ini memakai price-time priority.

Artinya:

1. Harga terbaik didahulukan.
2. Jika harga sama, order yang masuk lebih dulu didahulukan.

Contoh jual:

```text
ASK 10000 id=1 qty=5
ASK 10000 id=2 qty=5
```

Kalau ada buy yang ingin membeli `5` di harga `10000`, maka order `id=1` harus match dulu karena datang lebih dulu.

Ini mirip antrean kasir.

Kalau ada dua orang antre di kasir yang sama, orang yang datang lebih dulu dilayani lebih dulu.

## L1, L2, dan L3 Secara Awam

L1 biasanya hanya menunjukkan harga terbaik:

```text
best bid = 10000
best ask = 10010
```

L2 menunjukkan depth per harga:

```text
ASK 10010 qty=20
ASK 10020 qty=15
BID 10000 qty=30
BID  9990 qty=10
```

L3 menunjukkan order individual:

```text
ASK 10010 : [id=5 qty=7] [id=9 qty=13]
BID 10000 : [id=1 qty=10] [id=2 qty=20]
```

Project ini menyimpan semantik L3.

Artinya, engine tahu order individual mana yang berada di price level tertentu.

Ini penting untuk:

- cancel order cepat
- modify order cepat
- menjaga time priority
- debug matching secara detail

## Jenis Order di Project Ini

### Limit Order

Limit order adalah order dengan batas harga.

Contoh:

```text
LIMIT 1 B 10000 10
```

Artinya:

```text
Saya mau beli 10 unit, tapi tidak mau bayar lebih dari 10000.
```

Untuk sell:

```text
LIMIT 2 S 10005 5
```

Artinya:

```text
Saya mau jual 5 unit, tapi tidak mau jual di bawah 10005.
```

Limit order bisa langsung match atau bisa resting di book.

Resting berarti order belum match dan menunggu di order book.

### Market Order

Market order adalah order yang ingin langsung transaksi dengan harga terbaik yang tersedia.

Contoh:

```text
MARKET 3 B 5
```

Artinya:

```text
Saya mau beli 5 unit sekarang, ambil dari penjual termurah yang tersedia.
```

Market order tidak resting.

Kalau liquidity kurang, sisa quantity tidak masuk book.

Liquidity berarti jumlah order yang tersedia untuk ditransaksikan.

### IOC Order

IOC berarti Immediate-Or-Cancel.

Kalimat awamnya:

```text
Isi yang bisa diisi sekarang, sisanya batalkan.
```

Contoh:

```text
IOC 7 B 10005 10
```

Jika hanya tersedia `3` unit di harga itu, maka:

- `3` unit match
- sisa `7` unit dibatalkan

### FOK Order

FOK berarti Fill-Or-Kill.

Kalimat awamnya:

```text
Kalau tidak bisa terisi penuh, batalkan semuanya.
```

Contoh:

```text
FOK 9 B 10010 5
```

Jika tersedia `5` unit atau lebih, order dieksekusi.

Jika hanya tersedia `3` unit, order ditolak dan book tidak berubah.

### Cancel Order

Cancel berarti membatalkan order yang masih resting di book.

Contoh:

```text
CANCEL 1
```

Artinya:

```text
Batalkan order dengan ID 1.
```

Kalau order ID tidak ditemukan, engine mencetak rejection.

### Modify Order

Modify di project ini hanya mengubah quantity.

Contoh:

```text
MODIFY 1 3
```

Artinya:

```text
Ubah quantity order ID 1 menjadi 3.
```

Harga tidak berubah.

Karena harga tidak berubah, posisi order dalam antrean harga yang sama juga tidak di-reset.

## Skenario Step-by-Step

Bayangkan kita menjalankan command ini:

```text
LIMIT 1 B 10000 10
LIMIT 2 S 10005 5
LIMIT 3 B 10005 7
PRINT
```

### Step 1

```text
LIMIT 1 B 10000 10
```

Ada pembeli ingin beli `10` unit di harga maksimum `10000`.

Belum ada penjual.

Maka order masuk ke bid book.

Book:

```text
BID 10000 qty=10
```

### Step 2

```text
LIMIT 2 S 10005 5
```

Ada penjual ingin jual `5` unit di harga minimum `10005`.

Best bid masih `10000`.

Penjual minta `10005`, pembeli hanya mau `10000`.

Harga belum cocok.

Maka order masuk ke ask book.

Book:

```text
ASK 10005 qty=5
----------------
BID 10000 qty=10
```

### Step 3

```text
LIMIT 3 B 10005 7
```

Ada pembeli baru ingin beli `7` unit sampai harga `10005`.

Best ask adalah `10005`.

Harga cocok.

Order 3 membeli dari order 2 sebanyak `5` unit.

Tapi order 3 ingin membeli `7`, sedangkan order 2 hanya menjual `5`.

Maka:

- `5` unit match
- order 2 habis dan keluar dari book
- order 3 masih sisa `2`
- sisa order 3 masuk ke bid book di harga `10005`

Book akhir:

```text
BID 10005 qty=2
BID 10000 qty=10
```

Ini contoh partial fill.

Partial fill berarti order hanya terisi sebagian.

Full fill berarti order terisi seluruhnya.

## Kenapa Order ID Index Penting?

Bayangkan book punya 1 juta order.

Kalau ingin cancel order ID `123`, cara lambat adalah mencari satu per satu dari awal sampai ketemu.

Itu seperti mencari nama di tumpukan kertas tanpa daftar indeks.

Project ini memakai:

```text
std::unordered_map<OrderId, OrderLocation>
```

Ini seperti buku alamat.

Dengan order ID, engine bisa langsung tahu:

- order ada di sisi buy atau sell
- order ada di harga berapa
- iterator order-nya ada di mana

Maka cancel dan modify bisa jauh lebih cepat.

## Risk Manager Itu Apa?

Risk manager adalah penjaga sebelum order masuk engine.

Ia memastikan order tidak melanggar aturan dasar.

Contoh penolakan:

- quantity `0`
- harga `0` atau negatif
- order terlalu besar
- notional terlalu besar
- position akan melewati limit
- order ID duplicate

Notional berarti:

```text
harga * quantity
```

Contoh:

```text
price = 10000
qty   = 10
notional = 100000
```

Dalam sistem nyata, risk check sangat penting agar sistem tidak menerima order yang berbahaya.

## Position dan PnL Itu Apa?

Position adalah jumlah inventory yang dimiliki.

Kalau kita membeli `5`, position menjadi `+5`.

Kalau kita menjual `2`, position turun menjadi `+3`.

PnL berarti Profit and Loss.

Realized PnL adalah profit atau loss yang sudah terjadi karena posisi ditutup.

Contoh sederhana:

```text
Beli 5 unit di harga 100
Jual 5 unit di harga 110
Realized PnL = 50
```

Karena profit per unit `10`, quantity `5`, total profit `50`.

Project ini punya PnL tracker sederhana. Tujuannya edukatif, bukan accounting trading production.

## Replay Itu Apa?

Replay berarti menjalankan ulang command dari file.

Contoh:

```text
SEQ 1 100 LIMIT 1 B 10000 10
SEQ 2 120 LIMIT 2 S 10005 5
SEQ 3 140 LIMIT 3 B 10005 7
```

`SEQ` adalah sequence number.

Sequence number membantu memastikan event datang berurutan.

Kalau sequence lompat:

```text
SEQ 1 ...
SEQ 3 ...
```

Maka engine bisa memberi tahu:

```text
GAP_DETECTED expected=2 got=3
```

Ini penting di sistem market data nyata, karena kehilangan satu event bisa membuat book menjadi salah.

## Fuzz Test Itu Apa?

Fuzz test adalah test dengan banyak input acak.

Tapi di project ini random-nya deterministik.

Artinya:

```text
seed yang sama = urutan random yang sama
```

Tujuannya:

- menemukan bug yang tidak terpikir di test manual
- memastikan invariant tetap aman setelah banyak operasi random
- membuat bug bisa diulang

## Benchmark Itu Apa?

Benchmark adalah pengukuran performa.

Project ini menghitung:

- berapa event diproses
- berapa waktu yang dibutuhkan
- berapa events per second
- berapa order tersisa
- berapa price level tersisa
- berapa trade terjadi
- apakah invariant masih OK

Benchmark di sini bukan klaim production latency.

Ini adalah sinyal bahwa project punya performance awareness.

## Kenapa HFT Peduli Order Book?

HFT berarti High-Frequency Trading.

Secara awam, HFT adalah sistem trading yang mengambil keputusan sangat cepat berdasarkan perubahan market.

Dalam HFT, order book penting karena:

- best bid dan best ask berubah sangat cepat
- spread bisa membuka peluang
- queue position menentukan apakah order kita akan kena fill
- market data bisa datang ribuan sampai jutaan event per detik
- latency kecil bisa mempengaruhi hasil

Matching engine dan order book adalah fondasi untuk memahami market microstructure.

Market microstructure berarti cara market elektronik bekerja di level detail:

- order masuk
- order antre
- order match
- order cancel
- harga berubah
- liquidity muncul dan hilang

## Apa yang Membuat Order Book Engine Competitive?

Untuk sistem skala tinggi, yang membuat engine kompetitif bukan hanya fitur.

Yang penting adalah:

### 1. Correctness

Engine harus benar.

Kalau price-time priority salah, hasil matching salah.

Kalau cancel salah, order bisa hilang atau masih aktif padahal sudah dibatalkan.

Kalau invariant rusak, book bisa menampilkan harga yang tidak valid.

Correctness adalah pondasi.

### 2. Determinism

Input yang sama harus menghasilkan output yang sama.

Ini penting untuk:

- testing
- replay
- debugging
- audit

Jika bug terjadi di event ke-50000, kita harus bisa replay sampai event itu dan melihat bug yang sama.

### 3. Data Structure

Struktur data menentukan performa.

Project ini memakai:

- `std::map` untuk price levels
- `std::list` untuk FIFO order queue
- `std::unordered_map` untuk order index

Ini bagus untuk prototype yang jelas dan benar.

Untuk production HFT, struktur data bisa lebih ekstrem:

- flat array price ladder
- custom allocator
- memory pool
- intrusive list
- lock-free queue
- cache-friendly layout

### 4. Memory Management

Di HFT nyata, alokasi memory mendadak bisa mahal.

Ibarat restoran cepat saji:

Kalau setiap ada pesanan koki harus membeli piring baru dulu, layanan jadi lambat.

Memory pool seperti menyiapkan banyak piring dari awal.

Project ini belum memakai memory pool. Itu sengaja karena project ini fokus pada correctness dan readability dulu.

### 5. Latency

Latency adalah waktu dari event masuk sampai response keluar.

Dalam HFT, latency kecil sangat penting.

Tapi latency bukan cuma soal bahasa C++.

Latency juga dipengaruhi:

- CPU cache
- memory allocation
- branch prediction
- network
- kernel bypass
- exchange protocol
- hardware

Project ini belum mengejar latency production.

### 6. Replayability

Sistem yang baik harus bisa menjawab:

```text
Kenapa book bisa sampai state ini?
Event apa yang menyebabkan trade ini?
Apakah ada sequence yang hilang?
```

Itulah alasan replay mode dan sequence gap detection ada di project ini.

## Batasan Project Ini

Project ini kuat sebagai portfolio prototype, tapi tetap ada batasan.

### 1. Satu Symbol Saja

Project ini seperti hanya mengelola satu jenis barang di pasar.

Misalnya hanya apel.

Di dunia nyata, exchange bisa punya ribuan symbol:

- saham A
- saham B
- futures C
- option D
- crypto pair E

Setiap symbol punya order book sendiri.

Kalau project ini diperbesar, kita perlu membuat banyak order book, satu untuk setiap symbol.

### 2. Single Threaded

Project ini berjalan satu thread.

Ibarat satu petugas pasar yang mengurus semua order.

Untuk edukasi, ini bagus karena lebih mudah dipahami dan deterministic.

Di sistem besar, bisa ada banyak thread atau proses:

- feed handler
- order gateway
- risk engine
- matching engine
- market data publisher
- strategy engine

Tapi multi-threading membawa kompleksitas besar:

- race condition
- locking
- ordering event
- memory synchronization

### 3. Belum Network Feed Handler

Project ini menerima command dari keyboard atau file.

Di dunia nyata, market data datang dari network.

Biasanya dari protocol exchange seperti:

- ITCH
- OUCH
- FIX
- binary proprietary protocol

Project ini belum sampai sana.

### 4. Belum Custom Allocator atau Memory Pool

Project ini memakai container standard seperti `std::map`, `std::list`, dan `std::unordered_map`.

Itu bagus untuk kejelasan.

Tapi production HFT sering butuh memory layout yang lebih terkontrol.

### 5. Belum Lock-Free

Lock-free berarti struktur data didesain agar thread tidak saling menunggu lock.

Project ini belum butuh itu karena single-threaded.

Untuk prototype ini, lock-free akan membuat code jauh lebih sulit dibaca.

### 6. Belum Kernel Bypass

Kernel bypass adalah teknik network latency rendah agar packet tidak melewati jalur kernel OS biasa.

Contoh teknologi:

- DPDK
- Solarflare/OpenOnload
- RDMA

Project ini tidak menyentuh networking, jadi belum relevan.

### 7. Belum FPGA

FPGA adalah hardware programmable untuk latency sangat rendah.

Beberapa HFT firm memakai FPGA untuk bagian tertentu.

Project ini murni software C++.

### 8. Benchmark Masih Sederhana

Benchmark project ini mengukur throughput event.

Production benchmark biasanya jauh lebih detail:

- p50 latency
- p99 latency
- p99.9 latency
- CPU pinning
- cache misses
- allocation count
- branch misses
- warmup phase
- realistic market data replay

Project ini belum sampai sana.

## Skala Project Ini Ibarat Apa?

Ibarat membangun sistem bandara.

Project ini adalah:

```text
Satu loket check-in yang rapi, disiplin, dan bisa diuji.
```

Ia sudah punya:

- antrean
- aturan prioritas
- validasi tiket
- catatan transaksi
- test
- replay
- benchmark

Tapi bandara dunia nyata punya:

- ribuan penumpang per menit
- banyak terminal
- sistem bagasi
- security
- jaringan antar maskapai
- monitoring
- failover
- backup

Jadi project ini bukan bandara internasional penuh.

Tapi ini fondasi yang benar untuk menunjukkan kamu paham cara membuat loket intinya bekerja dengan benar.

## Kalau Project Ini Diperbesar, Apa yang Dioptimasi?

Urutan upgrade realistis:

1. Pisahkan multi-symbol book.
2. Tambahkan market data feed parser.
3. Tambahkan binary protocol encoder/decoder.
4. Tambahkan memory pool untuk order allocation.
5. Ganti struktur data agar lebih cache-friendly.
6. Tambahkan latency histogram.
7. Tambahkan benchmark dengan replay data realistis.
8. Tambahkan snapshot recovery.
9. Tambahkan persistent event log.
10. Tambahkan gateway untuk strategy.

Tapi untuk portfolio awal, fitur ini tidak wajib.

Kalau terlalu banyak fitur production dipaksakan dari awal, project bisa menjadi besar tetapi tidak jelas.

Project ini memilih fondasi yang lebih sehat:

- matching benar
- state book konsisten
- test jelas
- replay ada
- benchmark ada
- docs bisa dibaca

## Cara Membaca Output

Contoh:

```text
ACCEPTED seq=1 id=1 price=10000 qty=10
```

Artinya order diterima.

```text
TRADE seq=3 aggressor_id=3 resting_id=2 aggressor_side=BUY price=10005 qty=5
```

Artinya terjadi transaksi.

- `aggressor_id`: order yang datang dan memicu match
- `resting_id`: order yang sudah menunggu di book
- `aggressor_side`: sisi order yang datang
- `price`: harga transaksi
- `qty`: quantity transaksi

```text
PARTIAL seq=4 id=3 filled=5 leaves=2 price=10005
```

Artinya order `3` terisi sebagian.

- `filled=5`: sudah terisi 5
- `leaves=2`: masih sisa 2

```text
REJECTED seq=18 id=11 reason=INSUFFICIENT_LIQUIDITY
```

Artinya order ditolak karena liquidity tidak cukup.

## Kenapa Project Ini Layak untuk Portfolio?

Karena project ini menunjukkan beberapa kemampuan penting:

- paham market microstructure dasar
- paham price-time priority
- paham L3 order book
- paham cancel/modify via order index
- paham invariant checking
- paham deterministic fuzz testing
- paham benchmark sederhana
- paham risk check dasar
- paham replay dan gap detection
- paham struktur C++ project yang bisa dipublish

Untuk level portfolio, ini sudah kuat.

Yang penting adalah menjelaskan batasannya dengan jujur.

Jangan klaim ini production exchange.

Klaim yang tepat:

```text
Educational single-threaded L3 order book and matching engine prototype in C++20.
```
