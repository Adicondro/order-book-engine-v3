# Command Reference

Ini referensi singkat command yang bisa diketik di interactive mode atau file mode.

## Basic Commands

### LIMIT

```text
LIMIT id B|S price qty
```

Contoh:

```text
LIMIT 1 B 10000 10
LIMIT 2 S 10005 5
```

Market-data-style alias:

```text
ADD id B|S price qty
```

### MARKET

```text
MARKET id B|S qty
```

Contoh:

```text
MARKET 3 B 5
```

### IOC

```text
IOC id B|S price qty
```

Contoh:

```text
IOC 4 B 10005 10
```

### FOK

```text
FOK id B|S price qty
```

Contoh:

```text
FOK 5 B 10010 5
```

### CANCEL

```text
CANCEL id
```

Contoh:

```text
CANCEL 1
```

Market-data-style alias:

```text
DELETE id
```

### MODIFY

```text
MODIFY id qty
```

Contoh:

```text
MODIFY 1 3
```

Modify hanya mengubah quantity.

Market-data-style alias:

```text
REPLACE id qty
```

### PRINT

```text
PRINT
```

Mencetak depth book.

Format `PRINT` memakai ladder view: ask yang lebih tinggi tampil di atas, best ask berada dekat garis spread, lalu bid tampil dari harga tertinggi ke terendah. Ini membuat harga terbaik di kedua sisi dekat dengan garis tengah book.

### PRINT_L3

```text
PRINT_L3
```

Mencetak order individual di setiap price level.

`PRINT_L3` memakai urutan ladder yang sama dengan `PRINT`.

### SNAPSHOT

```text
SNAPSHOT
```

Mencetak snapshot ringkas bid dan ask.

### CHECK

```text
CHECK
```

Menjalankan invariant checker.

### CLEAR

```text
CLEAR
```

Menghapus isi book.

### HELP

```text
HELP
```

Menampilkan command yang tersedia.

### EXIT

```text
EXIT
```

Keluar dari interactive mode.

## Replay Commands

Replay command menambahkan sequence number dan timestamp di depan command biasa.

Format:

```text
SEQ seq_no timestamp_ns COMMAND ...
```

Contoh:

```text
SEQ 1 100 LIMIT 1 B 10000 10
SEQ 2 120 LIMIT 2 S 10005 5
SEQ 3 140 MARKET 3 B 3
```

Jika sequence tidak berurutan, replay mode mencetak:

```text
GAP_DETECTED expected=2 got=3
```

## Market Data Replay Aliases

Replay juga menerima prefix `MD` untuk file market-data-style:

```text
MD seq_no timestamp_ns ADD     id B|S price qty
MD seq_no timestamp_ns DELETE  id
MD seq_no timestamp_ns REPLACE id qty
```

Alias ini dipetakan ke engine command yang sama:

```text
ADD     -> LIMIT
DELETE  -> CANCEL
REPLACE -> MODIFY
```

Contoh:

```text
MD 1 100 ADD 1 B 10000 10
MD 2 120 ADD 2 S 10005 5
MD 3 140 ADD 3 B 10005 7
```
