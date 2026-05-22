# Features

Dokumen ini menjelaskan fitur OrderBook_v3 dengan bahasa yang lebih awam.

## Order Book L3

L3 berarti engine menyimpan order satu per satu, bukan hanya total quantity di setiap harga.

Contoh:

```text
BID 10000 : [id=1 qty=5] [id=2 qty=3]
```

Artinya ada dua order berbeda di harga yang sama. Urutan ini penting karena matching memakai time priority.

Tampilan `PRINT` dan `PRINT_L3` memakai ladder view: ask lebih tinggi berada di atas, best ask berada dekat garis spread, dan bid tampil dari harga tertinggi ke terendah. Ini mengikuti cara umum membaca price ladder, yaitu harga terbaik di dua sisi berada dekat garis tengah.

## Price-Time Priority

Matching mengikuti dua aturan:

1. Harga terbaik diprioritaskan.
2. Jika harga sama, order yang lebih dulu masuk diprioritaskan.

Untuk buy order, engine mencari ask termurah.

Untuk sell order, engine mencari bid tertinggi.

## Order Type

### Limit Order

Order dengan batas harga.

Buy limit hanya akan membeli di harga sama atau lebih murah dari limit price.

Sell limit hanya akan menjual di harga sama atau lebih mahal dari limit price.

### Market Order

Order yang langsung mengambil liquidity terbaik yang tersedia. Jika book kosong atau liquidity kurang, sisa quantity tidak resting di book.

### IOC

Immediate-Or-Cancel. Order mencoba fill sekarang. Sisa yang tidak terisi langsung dibatalkan.

### FOK

Fill-Or-Kill. Order hanya dieksekusi jika seluruh quantity bisa terisi. Jika tidak cukup liquidity, order ditolak dan book tidak berubah.

## Cancel dan Modify

Cancel memakai `order_index`, sehingga engine tidak perlu mencari order dengan scanning seluruh book.

Modify saat ini hanya mengubah quantity. Harga tidak berubah, jadi time priority tidak di-reset.

## Execution Report

Setiap hasil order dicetak sebagai event, misalnya:

```text
ACCEPTED seq=1 id=1 price=10000 qty=10
TRADE seq=3 aggressor_id=3 resting_id=2 aggressor_side=BUY price=10005 qty=5
PARTIAL seq=4 id=3 filled=5 leaves=2 price=10005
CANCELLED seq=9 id=5
REJECTED seq=18 id=11 reason=INSUFFICIENT_LIQUIDITY
```

## Risk Manager

Risk manager menolak order jika:

- quantity invalid
- price invalid
- notional terlalu besar
- order membuat position melewati batas
- order ID duplicate

Default risk limit ada di `RiskLimits` pada `include/orderbook/types.hpp`.

## Position Tracker

Position tracker menghitung:

- net position
- average cost
- realized PnL sederhana

Tracker ini update dari trade yang benar-benar terjadi.

## Replay dan Determinism

Replay mode bisa membaca command dengan sequence number:

```text
SEQ 1 100 LIMIT 1 B 10000 10
SEQ 2 120 LIMIT 2 S 10005 5
```

Replay juga menerima format market-data-style:

```text
MD 1 100 ADD 1 B 10000 10
MD 2 120 ADD 2 S 10005 5
MD 3 140 REPLACE 1 8
```

Jika sequence hilang atau lompat, program memberi tahu:

```text
GAP_DETECTED expected=2 got=3
```

Event sequence sekarang dikelola oleh `OrderBook`, bukan global counter. Ini membuat replay lebih mudah dikontrol dan diuji.

## Invariant Checker

Invariant checker memastikan state book tetap sehat:

- best bid harus lebih kecil dari best ask
- total quantity price level harus sama dengan sum semua order di level itu
- semua order di `order_index` harus ada di book
- semua order di book harus ada di `order_index`
- tidak ada order quantity `0`
- tidak ada price level kosong
- spread tidak negatif

## Benchmark

Benchmark mencetak ringkasan performa:

```text
BENCH_RESULT events=10000 elapsed_ms=8.00 events_per_s=1249993 orders=34 levels=34 trades=8000 invariants=OK
```

Ini bukan latency benchmark production. Tujuannya memberi sinyal bahwa engine punya awareness terhadap throughput dan invariant setelah banyak event.
