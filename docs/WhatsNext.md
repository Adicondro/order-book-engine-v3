# WhatsNext

Dokumen ini menjawab dua pertanyaan:

- Batasan project saat ini sudah tepat atau belum.
- Kalau ingin naik level dari educational single-threaded prototype ke sistem yang lebih dekat dengan enterprise/production, bagian apa saja yang biasanya perlu ditambah.

Ringkasnya: batasan yang sudah ditulis di `ARCHITECTURE.md` benar. Project ini sekarang sudah berada di level matching engine prototype yang cukup jelas: ada L3 order book, price-time priority, market/limit/IOC/FOK, cancel/modify, risk check dasar, replay sederhana, invariant check, benchmark, dan position tracking sederhana.

Namun project ini belum menjadi production trading system. Production system bukan hanya matching order. Production system juga harus bisa menerima event dari jaringan, menjaga urutan event, pulih setelah crash, mengukur latency dengan benar, mengontrol risk secara ketat, diaudit, dipantau, dan dioperasikan dengan aman.

## Posisi Project Sekarang

Project ini saat ini berada di level:

```text
A: Educational single-threaded matching engine prototype
```

Yang sudah kuat:

- Struktur order book L3 jelas.
- Matching memakai price-time priority.
- Order type dasar sudah ada: limit, market, IOC, FOK.
- Cancel dan modify tidak perlu scan seluruh book karena ada `order_index`.
- Ada risk manager dasar.
- Ada replay command sederhana.
- Ada invariant checker.
- Ada benchmark throughput sederhana.
- Code masih mudah dibaca dan dipelajari.

Yang belum menjadi fokus:

- Latency rendah secara ekstrem.
- Integrasi exchange sungguhan.
- Recovery setelah crash.
- Multi-symbol routing.
- Deployment service.
- Monitoring dan audit production.
- Concurrency dan networking.

Ini posisi yang sehat untuk portfolio awal. Jangan langsung lompat ke FPGA atau kernel bypass sebelum correctness, replay, recovery, dan interface rapi.

## Batasan Yang Sudah Benar

Batasan ini benar:

- Belum memakai custom allocator.
- Belum memakai memory pool.
- Belum lock-free.
- Belum multi-symbol.
- Belum punya network feed handler.
- Belum memakai exchange protocol seperti ITCH, OUCH, atau FIX.
- Belum memakai kernel bypass.
- Belum memakai FPGA.
- Belum punya production-grade latency measurement.

Catatan penting:

- `lock-free` bukan syarat wajib untuk semua matching engine. Banyak desain production sengaja membuat matching loop single-threaded per partition supaya deterministik dan lebih mudah diaudit.
- `custom allocator` dan `memory pool` biasanya penting di hot path, tetapi sebaiknya ditambahkan setelah correctness dan ownership model sudah stabil.
- `kernel bypass` dan `FPGA` bukan kebutuhan semua enterprise. Itu biasanya muncul di sistem ultra-low-latency, bukan di semua trading platform.
- Single-threaded bukan masalah selama desainnya jelas. Yang penting adalah apakah satu thread itu menjadi event loop deterministik yang menerima input terurut dan menghasilkan output terurut.

## Batasan Tambahan Yang Penting

Selain daftar di atas, project ini juga belum memiliki beberapa hal yang biasanya ada di sistem lebih serius.

### Durability dan Recovery

Belum ada:

- Persistent event journal.
- Snapshot book ke disk.
- Restore state dari snapshot plus replay journal.
- Crash recovery.
- Idempotency untuk event yang diproses ulang.
- Audit trail lengkap untuk semua decision.

Kenapa penting:

Production system harus bisa menjawab: "Sebelum crash, state book terakhir apa? Order mana yang sudah diterima? Trade mana yang sudah terjadi? Setelah restart, apakah state sama persis?"

### Input dan Sequencing

Belum ada:

- Binary event format.
- Session management.
- Sequence number enforcement yang lengkap.
- Gap recovery.
- Duplicate event handling.
- Out-of-order event policy.
- Backpressure saat input lebih cepat dari engine.

Replay mode project ini sudah menjadi awal yang bagus. Selain `SEQ`, replay juga menerima prefix `MD` untuk market-data-style text dengan alias `ADD`, `DELETE`, dan `REPLACE`.

### Market Data Output

Belum ada:

- Incremental market data feed.
- Snapshot feed production.
- Trade feed.
- Book update sequence yang bisa dikonsumsi client.
- Recovery channel untuk client yang kehilangan update.

Saat ini `PRINT` dan `SNAPSHOT` cocok untuk belajar, tetapi production butuh output protocol yang bisa dibaca sistem lain.

### Order Gateway

Belum ada:

- Client session.
- Authentication.
- Authorization.
- Rate limit.
- Order state machine lengkap.
- ACK/reject/fill/cancel replace lifecycle seperti gateway nyata.
- Drop copy.

Matching engine production biasanya tidak langsung menerima input dari CLI. Ada gateway yang membersihkan, memvalidasi, memberi sequence, dan mengirim event ke matching core.

### Risk Management Production

Risk manager sekarang masih dasar.

Belum ada:

- Per-account risk.
- Per-symbol limit.
- Fat-finger check.
- Kill switch.
- Self-trade prevention.
- Throttle per client.
- Max order rate.
- Max open orders.
- Credit limit.
- Pre-trade risk gateway.
- Post-trade reconciliation.

Untuk sistem trading nyata, risk bukan fitur sampingan. Risk adalah bagian inti sebelum order sampai ke matching engine.

### Latency Measurement

Benchmark sekarang mengukur throughput sederhana.

Belum ada:

- Latency histogram.
- p50, p90, p99, p99.9, max latency.
- Separate measurement untuk parse, risk, match, publish.
- Warmup.
- Allocation count.
- CPU pinning.
- Clock source strategy.
- Hardware timestamping.
- Regression threshold di CI.

Production-grade latency measurement tidak cukup dengan total elapsed time. Tail latency sering lebih penting daripada average.

### Performance Engineering

Belum ada:

- Allocation-free hot path.
- Preallocated order objects.
- Memory pool.
- Cache-aware data layout.
- Branch miss analysis.
- CPU cache miss analysis.
- Flamegraph/profiler workflow.
- NUMA awareness.
- Stable load test.
- Soak test.

`std::map` dan `std::list` bagus untuk readability, tetapi belum tentu ideal untuk latency rendah karena node allocation dan pointer chasing.

### Multi-Symbol Architecture

Belum ada:

- Symbol registry.
- Satu `OrderBook` per symbol.
- Router dari incoming order ke symbol book.
- Partitioning/sharding.
- Cross-symbol risk.
- Multi-symbol snapshot.
- Independent sequence per symbol atau global sequence policy.

Desain production yang umum:

```text
Gateway -> Router -> Matching Partition -> Market Data Publisher
```

Satu partition bisa memegang satu symbol atau beberapa symbol. Matching loop di dalam partition sering tetap single-threaded agar deterministic.

### Networking dan Protocol

Belum ada:

- TCP/UDP server.
- Binary framing.
- Heartbeat.
- Reconnect handling.
- Session reset.
- Protocol versioning.
- FIX-like order entry.
- ITCH-like market data output.
- OUCH-like binary order entry.

Untuk belajar, command text dan market-data-style text sudah cukup. Untuk production-like simulator yang lebih jauh, protocol layer binary adalah langkah besar berikutnya.

### Observability dan Operasi

Belum ada:

- Structured logging.
- Metrics.
- Health check.
- Alerting.
- Config file.
- Runtime config reload policy.
- Deployment script.
- Service lifecycle.
- Dashboard.
- Incident/debug tooling.

Enterprise system harus bisa dioperasikan, bukan hanya bisa dijalankan dari terminal.

### Testing Yang Lebih Berat

Test sekarang sudah bagus untuk basic correctness.

Belum ada:

- Unit test dengan framework seperti Catch2 atau GoogleTest.
- Property-based testing.
- Golden replay test.
- Differential test melawan reference engine.
- Long-running randomized soak test.
- Determinism test.
- Crash/restart recovery test.
- Protocol parser fuzzing.
- Performance regression test.

Kalau project mau naik level, testing harus membuktikan behavior tetap benar saat fitur bertambah.

## Level Berikutnya

Roadmap ini bisa dipakai untuk melihat jarak dari project sekarang ke sistem yang lebih besar.

## Level A: Prototype Saat Ini

Status:

```text
Single process, single-threaded, CLI/file input, in-memory state.
```

Fokus:

- Belajar order book.
- Membuktikan price-time priority.
- Menjaga correctness dasar.
- Membuat code mudah dibaca.

Contoh fitur:

- Limit order.
- Market order.
- IOC/FOK.
- Cancel/modify.
- Print book.
- Replay text dan market-data-style text.
- Invariant check.

Project ini sudah berada di level ini.

## Level B: Engineering-Grade Matching Core

Target:

```text
Matching core masih single-threaded, tetapi lebih deterministic, testable, dan measurable.
```

Tambahan penting:

- Pisahkan input event, matching result, dan output event sebagai struct yang jelas.
- Jangan langsung print dari hot path. Return event ke caller.
- Tambahkan persistent event journal.
- Tambahkan snapshot dan restore.
- Tambahkan golden replay tests.
- Tambahkan latency histogram.
- Tambahkan allocation tracking.
- Tambahkan memory pool untuk order objects.
- Rapikan order lifecycle.
- Tambahkan self-trade prevention sederhana.

Ini level paling masuk akal untuk next milestone.

## Level C: Multi-Symbol Service

Target:

```text
Satu service menjalankan banyak order book.
```

Tambahan penting:

- `MatchingEngine` yang memegang banyak `OrderBook`.
- `SymbolId`.
- Order router berdasarkan symbol.
- Per-symbol sequence.
- Per-symbol snapshot.
- Per-account dan per-symbol risk.
- Market data publisher internal.
- Config untuk symbol list dan risk limit.

Catatan:

Single-threaded masih bisa dipertahankan untuk awal. Setelah itu baru pikirkan sharding:

```text
Thread 1 -> symbols A-F
Thread 2 -> symbols G-M
Thread 3 -> symbols N-Z
```

## Level D: Gateway dan Protocol Simulator

Target:

```text
Engine tidak lagi hanya menerima CLI, tetapi menerima event dari gateway/protocol.
```

Tambahan penting:

- TCP server sederhana.
- Binary protocol internal.
- Heartbeat.
- Session state.
- Sequence number per session.
- Reject saat message invalid.
- Market data stream.
- Replayable input log.
- Drop copy stream.

Ini membuat project mulai terasa seperti trading system, bukan hanya data structure exercise.

## Level E: Low-Latency Production-Like System

Target:

```text
Hot path mulai dioptimalkan serius.
```

Tambahan penting:

- Allocation-free matching path.
- Preallocated pools.
- Cache-aware containers.
- CPU pinning.
- Lock-free SPSC queue antar komponen.
- Batched publish.
- Kernel bypass jika targetnya ultra-low-latency.
- PTP/hardware timestamping jika butuh timestamp akurat.
- Profiling p99/p99.9.

Catatan:

Jangan mulai dari level ini. Tanpa recovery, test, dan event model yang rapi, optimasi latency akan membuat code lebih kompleks tanpa fondasi yang kuat.

## Level F: Enterprise Production System

Target:

```text
Sistem bisa dijalankan, dipantau, diaudit, di-upgrade, dan dipulihkan di lingkungan nyata.
```

Tambahan penting:

- High availability design.
- Disaster recovery.
- Deployment automation.
- Observability dashboard.
- Alerting.
- Centralized logs.
- Config management.
- Security model.
- Access control.
- Audit/compliance reports.
- Operational runbook.
- Incident response procedure.
- Change management.

Di level ini, engineering challenge bukan hanya C++ performance. Banyak pekerjaan ada di reliability, operations, compliance, dan integration.

## Prioritas Yang Paling Masuk Akal Untuk Project Ini

Urutan upgrade yang paling sehat:

1. Pisahkan matching logic dari printing.
2. Buat event output model: accepted, rejected, trade, fill, cancel, modify.
3. Tambahkan golden replay test berbasis file.
4. Tambahkan persistent event journal.
5. Tambahkan snapshot dan restore.
6. Tambahkan latency histogram.
7. Tambahkan multi-symbol wrapper.
8. Tambahkan market data publisher internal.
9. Tambahkan memory pool untuk order storage.
10. Tambahkan protocol simulator sederhana.

Yang belum perlu dikejar sekarang:

- FPGA.
- Kernel bypass.
- Full FIX engine.
- Lock-free semua komponen.
- Microsecond/nanosecond marketing claim tanpa measurement yang benar.

## Definisi "Production-Grade" Untuk Project Ini

Versi production-grade minimal seharusnya bisa menjawab pertanyaan berikut:

- Kalau proses crash, bagaimana state dipulihkan?
- Kalau event replay dijalankan ulang, apakah output sama persis?
- Kalau input duplicate datang, apa yang terjadi?
- Kalau sequence lompat, apa policy-nya?
- Kalau order ditolak, apakah alasannya bisa diaudit?
- Kalau latency naik, metric mana yang menunjukkan penyebabnya?
- Kalau client disconnect, bagaimana session dipulihkan?
- Kalau satu symbol ramai, apakah symbol lain ikut terganggu?
- Kalau risk limit berubah, bagaimana config dikelola?
- Kalau ada bug matching, apakah test bisa mereproduksi dari journal?

Jika jawaban untuk pertanyaan ini belum ada, sistem masih prototype atau production-like simulator, belum production system.

## Kesimpulan

Batasan yang sudah ditulis benar. Tambahan batasan terbesar bukan hanya soal `allocator`, `lock-free`, `kernel bypass`, atau `FPGA`.

Gap utama dari project ini ke enterprise adalah:

- durability
- recovery
- protocol
- session management
- risk model
- observability
- deterministic audit
- latency measurement
- operational readiness

Next step terbaik adalah membuat core lebih event-driven dan replayable dulu. Setelah itu baru masuk ke multi-symbol, gateway, memory pool, dan latency optimization.
