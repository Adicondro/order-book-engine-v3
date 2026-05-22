# Vocabulary: Order Book dan Matching Engine

Dokumen ini adalah glossary singkat untuk istilah-istilah yang muncul di project OrderBook_v3. Formatnya dibuat cepat dibaca, supaya kalau ditanya orang kamu bisa menjelaskan secara ringkas dan tepat.

## A

### Add Order

Proses memasukkan order baru ke matching engine.

### Aggressor

Order yang datang belakangan dan langsung memicu transaksi dengan order yang sudah ada di book.

Contoh: sell order sudah menunggu, lalu buy order baru datang dan match. Buy order itu adalah aggressor.

### Ask

Harga jual. Ask side berisi orang yang ingin menjual.

### Ask Side

Sisi order book yang berisi semua order jual.

### Average Cost

Harga rata-rata posisi yang sedang dipegang. Dipakai untuk menghitung PnL sederhana.

## B

### Benchmark

Pengukuran performa program. Di project ini benchmark mengukur jumlah event, waktu proses, events per second, jumlah order, jumlah level, jumlah trade, dan status invariant.

### Best Ask

Harga jual terendah yang tersedia di order book.

### Best Bid

Harga beli tertinggi yang tersedia di order book.

### Bid

Harga beli. Bid side berisi orang yang ingin membeli.

### Bid Side

Sisi order book yang berisi semua order beli.

### Book

Singkatan dari order book.

### Book Snapshot

Foto keadaan order book pada suatu waktu tertentu. Biasanya berisi daftar bid dan ask beserta quantity.

## C

### Cancel Order

Membatalkan order yang masih menunggu di order book.

### CMake

Tool untuk mengatur proses build C++. CMake membaca `CMakeLists.txt` lalu membuat instruksi build untuk compiler.

### CMakeLists.txt

File konfigurasi CMake. Isinya menjelaskan file mana yang di-compile, target executable apa yang dibuat, dan standard C++ apa yang dipakai.

### Command Parser

Bagian program yang mengubah input teks seperti `LIMIT 1 B 10000 10` menjadi data yang bisa diproses engine.

### Compile

Proses mengubah source code C++ menjadi executable/binary yang bisa dijalankan.

### Crossed Book

Kondisi tidak sehat ketika best bid lebih besar atau sama dengan best ask setelah matching selesai. Dalam order book normal, kondisi ini seharusnya langsung dimatch dan tidak tersisa.

## D

### Debug Mode

Mode untuk membantu pengecekan. Di project ini debug mode menjalankan invariant checker setelah event.

### Deterministic

Input yang sama menghasilkan output yang sama. Penting untuk replay, debugging, dan testing.

### Depth

Jumlah liquidity pada beberapa price level di order book.

Contoh depth:

```text
ASK 10020 qty=5
ASK 10010 qty=3
BID 10000 qty=7
BID 9990 qty=10
```

### Docker

Tool untuk menjalankan program dalam container, supaya environment lebih konsisten.

### Dockerfile

File yang menjelaskan cara membangun Docker image untuk project.

## E

### Event

Satu kejadian dalam sistem. Contoh event: order diterima, trade terjadi, order dibatalkan, order ditolak.

### Event Sequencing

Pemberian nomor urut pada event. Berguna untuk replay, audit, dan gap detection.

### Exchange

Tempat elektronik tempat order beli dan jual dipertemukan. Contoh: BEI, Binance, Nasdaq, CME.

### Execution Report

Laporan hasil proses order. Contoh: accepted, rejected, partial fill, full fill, cancelled, modified.

## F

### FIFO

First In, First Out. Yang masuk lebih dulu keluar atau diproses lebih dulu.

Dalam order book, FIFO dipakai untuk order pada harga yang sama.

### Fill

Bagian order yang berhasil ditransaksikan.

### FOK

Fill-Or-Kill. Order harus terisi penuh sekarang juga. Kalau tidak bisa penuh, order ditolak dan book tidak berubah.

### Full Fill

Order terisi seluruhnya.

### Fuzz Test

Test dengan banyak input acak. Di project ini random memakai seed, sehingga bisa diulang secara deterministik.

## G

### Gap Detection

Deteksi sequence number yang hilang atau lompat.

Contoh:

```text
SEQ 1
SEQ 3
```

Artinya `SEQ 2` hilang, maka terjadi gap.

## H

### Header File

File `.hpp` di C++. Biasanya berisi deklarasi class, function, struct, dan enum.

### HFT

High-Frequency Trading. Sistem trading yang memproses market data dan order dengan sangat cepat.

## I

### IOC

Immediate-Or-Cancel. Order mencoba terisi sekarang. Sisa yang tidak terisi langsung dibatalkan.

### Invariant

Aturan internal yang harus selalu benar agar order book sehat.

Contoh invariant: best bid harus lebih kecil dari best ask setelah matching selesai.

### Invariant Checker

Bagian program yang memeriksa apakah semua invariant masih benar.

### Inventory

Jumlah posisi yang dipegang. Mirip dengan net position.

## L

### Latency

Waktu yang dibutuhkan sistem untuk memproses sesuatu. Dalam HFT, latency kecil sangat penting.

### Leaves Quantity

Sisa quantity order yang belum terisi.

### L1

Level 1 market data. Biasanya hanya best bid dan best ask.

### L2

Level 2 market data. Biasanya depth per price level, tapi tidak menampilkan order individual.

### L3

Level 3 market data/order book. Menampilkan order individual pada setiap price level.

### Limit Order

Order dengan batas harga. Buy limit tidak membeli di atas limit price. Sell limit tidak menjual di bawah limit price.

### Liquidity

Quantity yang tersedia untuk ditransaksikan di order book.

### Liquidity Flag

Label yang menjelaskan apakah order menambah liquidity atau mengambil liquidity. Contoh: maker dan taker.

### Lot

Satuan transaksi minimum di beberapa market. Misalnya di saham Indonesia, transaksi biasanya memakai lot. Project ini belum mensimulasikan aturan lot exchange tertentu.

## M

### Maker

Order yang menambah liquidity ke book, biasanya order yang resting.

### Market Data

Data perubahan market, seperti order book update, trade, best bid, best ask, dan snapshot.

### Market Data Replay

Menjalankan ulang data market atau command historis dari file.

### Market Maker

Pelaku atau strategi yang menyediakan bid dan ask sekaligus untuk memberi liquidity dan mencoba mendapatkan spread.

### Market Making Strategy

Strategi yang quote buy dan sell di sekitar best bid dan best ask.

### Market Microstructure

Ilmu tentang bagaimana market elektronik bekerja di level detail: order masuk, antre, match, cancel, dan membentuk harga.

### Market Order

Order yang langsung mengambil liquidity terbaik yang tersedia. Market order tidak resting di book.

### Match

Ketika order beli dan order jual bertemu dan transaksi terjadi.

### Matching Engine

Komponen yang mencocokkan order beli dan jual berdasarkan aturan market.

### Mid Price

Harga tengah antara best bid dan best ask.

```text
mid = (best bid + best ask) / 2
```

### Modify Order

Mengubah order yang masih resting. Di project ini modify hanya mengubah quantity.

## N

### Net Position

Jumlah posisi bersih.

Contoh: beli 10 lalu jual 3, net position = 7.

### Notional

Nilai transaksi secara kasar.

```text
notional = price * quantity
```

## O

### Order

Instruksi untuk membeli atau menjual.

### Order Book

Daftar order beli dan jual yang belum match.

### Order Count

Jumlah order resting yang saat ini ada di book.

### Order ID

Identitas unik untuk order.

### Order Index

Struktur data untuk mencari order berdasarkan order ID dengan cepat.

Di project ini menggunakan:

```text
std::unordered_map<OrderId, OrderLocation>
```

### Order Location

Informasi posisi order di book: sisi buy/sell, harga, dan iterator ke node order.

### Order Type

Jenis order. Di project ini: Limit, Market, IOC, FOK.

## P

### Partial Fill

Order hanya terisi sebagian.

Contoh order quantity `10`, hanya match `4`, maka sisa `6`.

### PnL

Profit and Loss. Ukuran untung atau rugi.

### Position

Jumlah inventory yang dimiliki setelah trade.

### Price

Harga order. Di project ini price memakai integer tick, bukan floating point.

### Price Level

Satu titik harga di order book.

Contoh: semua buy order di harga `10000` berada di price level `10000`.

### Price-Time Priority

Aturan matching: harga terbaik didahulukan, lalu order yang datang lebih dulu didahulukan.

### Production Grade

Kualitas sistem yang siap dipakai di lingkungan nyata dengan reliability, monitoring, latency, error handling, dan scale yang serius. Project ini belum production grade.

## Q

### Quantity

Jumlah unit yang ingin dibeli atau dijual.

### Queue

Antrean order pada harga yang sama.

## R

### Realized PnL

Untung atau rugi yang sudah terjadi karena posisi ditutup.

### Replay

Menjalankan ulang command atau event dari file.

### Resting Order

Order yang belum match dan masih menunggu di order book.

### Rejection

Penolakan order oleh sistem.

### Reject Reason

Alasan order ditolak. Contoh: invalid quantity, invalid price, duplicate order ID, insufficient liquidity.

### Risk Check

Validasi sebelum order diterima. Tujuannya mencegah order berbahaya atau tidak valid masuk ke engine.

### Risk Limits

Batas yang dipakai risk manager. Contoh: max order quantity, max notional, max position, min price, max price.

### Risk Manager

Komponen yang memeriksa order sebelum diproses matching engine.

## S

### Scenario Runner

Bagian program yang menjalankan command dari interactive input, file mode, demo, atau replay.

### Sequence Number

Nomor urut event atau command.

### Single Symbol

Engine hanya mengelola satu instrument/market. Contoh hanya satu saham atau satu pair crypto.

### Single Threaded

Program berjalan di satu thread. Lebih mudah dipahami dan deterministic, tapi belum memanfaatkan parallelism.

### Snapshot

Salinan keadaan book pada suatu waktu.

### Spread

Jarak antara best ask dan best bid.

```text
spread = best ask - best bid
```

### Strategy

Aturan atau algoritma yang menghasilkan order berdasarkan keadaan market.

### Structured Log

Output log dengan format konsisten sehingga mudah dibaca manusia dan mudah diparse.

Contoh:

```text
TRADE seq=3 aggressor_id=3 resting_id=2 price=10005 qty=5
```

## T

### Taker

Order yang mengambil liquidity dari book. Biasanya order yang langsung match.

### Tick

Satuan harga terkecil yang dipakai engine.

### Timestamp

Waktu event terjadi. Di replay mode, timestamp bisa berasal dari file input.

### Trade

Transaksi yang benar-benar terjadi antara order beli dan order jual.

### Trade Count

Jumlah trade yang terjadi.

### Trade Report

Laporan bahwa trade terjadi, berisi ID order, harga, quantity, dan sisi aggressor.

### Throughput

Jumlah event yang bisa diproses per detik.

## U

### Unknown Order

Order ID yang tidak ditemukan, misalnya saat cancel atau modify.

## V

### Value Semantics

Gaya C++ di mana object bisa disalin atau dipindahkan dengan jelas tanpa ownership yang membingungkan.

## W

### Working Directory

Folder tempat command dijalankan di terminal.

## Istilah C++ dan Project Structure

### `.cpp`

File implementasi C++. Biasanya berisi isi function dan logic utama.

### `.hpp`

Header file C++. Biasanya berisi deklarasi class, struct, enum, dan function.

### `src/`

Folder source implementation.

### `include/`

Folder header/public API.

### `apps/`

Folder entry point aplikasi, termasuk `main()`.

### `tests/`

Folder test.

### `benchmarks/`

Folder benchmark.

### `docs/`

Folder dokumentasi.

### `examples/`

Folder contoh input.

### `cmake-build-debug/`

Folder hasil build dari CMake atau CLion. Ini file generate, bukan source code.

### `.gitignore`

File yang memberi tahu Git file mana yang tidak perlu masuk version control.

### `.dockerignore`

File yang memberi tahu Docker file mana yang tidak perlu masuk build context.

