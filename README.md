# Ring-buffer blog example flow

## 1. C++23 without Contracts or manual checks

File: `01_ring_buffer_without_contracts.cpp`

```bash
g++ -std=c++23 \
    -Wall \
    -Wextra \
    -Wpedantic \
    01_ring_buffer_without_contracts.cpp \
    -o 01_ring_buffer_without_contracts
```

```bash
./01_ring_buffer_without_contracts
```

The 100-byte second record is written when only 80 bytes are available. The call proceeds and
corrupts the unread first record.

## 2. The same program with C++26 Contracts

File: `02_ring_buffer_with_contracts.cpp`

```bash
g++ -std=c++26 \
    -fcontracts \
    -fcontract-evaluation-semantic=enforce \
    -Wall \
    -Wextra \
    -Wpedantic \
    02_ring_buffer_with_contracts.cpp \
    -o 02_ring_buffer_with_contracts
```

```bash
./02_ring_buffer_with_contracts
```

The second call to `write()` violates `record.size() <= available()`. With `enforce`, the contract
violation is reported and the process terminates before the function body is entered.

## 3. The same check written manually in C++23

File: `03_ring_buffer_with_manual_checks.cpp`

```bash
g++ -std=c++23 \
    -Wall \
    -Wextra \
    -Wpedantic \
    03_ring_buffer_with_manual_checks.cpp \
    -o 03_ring_buffer_with_manual_checks
```

```bash
./03_ring_buffer_with_manual_checks
```

The manual `if` detects the same invalid call and terminates the program.

## 4. Compare the public interfaces

Files:

- `04_interface_comparison/cpp23/telemetry/ring_buffer.hpp`
- `04_interface_comparison/cpp26/telemetry/ring_buffer.hpp`

The C++23 requirement is expressed in a comment while the checks themselves are hidden inside the
implementation. In the C++26 declaration, the requirements are compiler-visible expressions placed
directly on the public function declaration.
