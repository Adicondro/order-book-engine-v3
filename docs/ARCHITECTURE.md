# Architecture Notes

Dokumen ini menjelaskan desain internal OrderBook_v3 secara ringkas.

## Tujuan Desain

Project ini dibuat sebagai prototype profesional, bukan sebagai production exchange engine.

Prioritas desain:

- correctness
- price-time priority
- replayability
- deterministic testing
- readable C++20
- mudah dipisah dan dikembangkan

## Komponen Utama

## `OrderBook`

`OrderBook` adalah pusat matching engine.

Tanggung jawabnya:

- menyimpan bid dan ask book
- matching incoming order
- membuat trade report
- membuat execution report
- menjaga order index
- menjalankan invariant checker
- menghubungkan risk manager dan position tracker

Struktur data utama:

```cpp
std::map<Price, PriceLevel, std::greater<Price>> bids;
std::map<Price, PriceLevel, std::less<Price>> asks;
std::unordered_map<OrderId, OrderLocation> order_index;
std::list<Order> orders_per_price_level;
```

Kenapa `std::map`?

- price level selalu terurut
- best bid ada di awal `bids`
- best ask ada di awal `asks`

Kenapa `std::list`?

- iterator tetap valid untuk order yang resting
- mudah erase order saat cancel atau fill
- menjaga FIFO order pada price level yang sama

## `RiskManager`

`RiskManager` memeriksa order sebelum masuk matching engine.

Risk check:

- duplicate order ID
- invalid quantity
- invalid price
- max notional
- max position

Risk manager dipakai oleh `OrderBook`, jadi rejection terjadi sebelum state book berubah.

## `PositionTracker`

`PositionTracker` update dari trade yang benar-benar terjadi.

Yang dilacak:

- net quantity
- average cost
- realized PnL sederhana

Ini membantu menunjukkan bahwa engine tidak hanya matching order, tetapi juga punya konsep trading state.

## `ScenarioRunner`

`ScenarioRunner` membaca command dan memanggil `OrderBook`.

Contoh command:

```text
LIMIT 1 B 10000 10
CANCEL 1
PRINT
```

Replay command juga diproses di sini:

```text
SEQ 1 100 LIMIT 1 B 10000 10
```

Market-data-style replay juga diproses di sini:

```text
MD 1 100 ADD 1 B 10000 10
```

## `CommandParser`

`CommandParser` mengubah string input menjadi struct `Command`.

Ini membuat parsing terpisah dari matching logic.

## `Strategy`

`Strategy` adalah interface untuk strategi.

`SimpleMarketMaker` adalah contoh implementasi yang:

- membaca best bid dan best ask
- quote buy di best_bid + 1
- quote sell di best_ask - 1
- memakai inventory limit sederhana

Ini hanya simulasi edukatif.

## `TestRunner`

`TestRunner` menjalankan manual test suite tanpa library eksternal.

Kenapa tidak GoogleTest atau Catch2?

Karena project ini sengaja tidak memakai external dependency. Untuk portfolio awal, test manual cukup untuk menunjukkan correctness dasar.

## `BenchmarkRunner`

`BenchmarkRunner` membuat synthetic event stream dan mengukur throughput.

Output penting:

- events
- elapsed time
- events per second
- final order count
- final level count
- total trades
- invariant status

## Event Sequencing

Setiap `OrderBook` punya sequence counter sendiri.

Ini lebih baik daripada global mutable sequence karena:

- test lebih mudah diulang
- replay lebih deterministik
- beberapa `OrderBook` di test tidak saling mengganggu

Replay mode bisa memakai sequence input sebagai anchor.

## Kompleksitas Operasi

Add resting order:

```text
O(log L)
```

`L` adalah jumlah price level.

Matching:

```text
O(log L + M)
```

`M` adalah jumlah resting order yang matched.

Cancel:

```text
O(1) amortized
```

Karena ada `order_index` yang menunjuk langsung ke lokasi order.

Modify quantity:

```text
O(1) amortized
```

Karena modify hanya mengubah quantity, bukan price.

Best bid dan best ask:

```text
O(1)
```

Karena price terbaik ada di awal `std::map`.

Print depth:

```text
O(L)
```

Karena perlu mencetak price level.

## Batasan

Project ini belum:

- memakai custom allocator
- memakai memory pool
- lock-free
- multi-symbol
- punya network feed handler
- memakai exchange protocol seperti ITCH, OUCH, atau FIX
- memakai kernel bypass
- memakai FPGA
- production-grade latency measurement

Ini masih educational single-threaded matching engine prototype.
