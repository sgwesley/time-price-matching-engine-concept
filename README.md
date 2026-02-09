# Time Price Matching Engine (Study Project)

## Overview

This project is a conceptual implementation of a time price matching engine, created for study and experimentation purposes.

Unlike production trading systems that rely on standardized messaging protocols such as FIX, this engine intentionally uses UDP ingress and stdout publishing. The goal is to focus on the core concepts of order matching and price discovery without introducing the complexity and overhead of full scale messaging infrastructure.

The system was designed with the following goals:

* Separation of concerns. The event loop remains simple and clearly separated from order book and matching logic.
* Simplicity. Unnecessary abstractions are avoided in favor of explicit and readable code.
* Low latency. Lock free queues are used for inter thread communication, and the critical path of the matching logic is kept as short as possible.

This is not a production ready matching engine. It is a controlled environment to explore design trade offs related to performance, concurrency, and data structures.

## Message Specification

### Incoming messages

* New order  
  `N, user(int), symbol(string), price(int), qty(int), side(char B or S), userOrderId(int)`

* Cancel order  
  `C, user(int), userOrderId(int)`

### Outgoing messages

* Order acknowledgement  
  `A, userId, userOrderId`

* Cancel acknowledgement  
  `C, userId, userOrderId`

* Trade execution  
  `T, userIdBuy, userOrderIdBuy, userIdSell, userOrderIdSell, price, quantity`

* Top of book update per side  
  `B, side (B or S), price, totalQuantity`  
  `-` indicates side elimination

## Implementation Overview

* **Message**  
  `include/message.h`  
  CSV parser for incoming messages. Supports New (`N`) and Cancel (`C`). Parsing is defensive and returns an optional `Message`.

* **Order**  
  `include/order_book.h`  
  Internal persistent order model used by the order book. Contains id, side, quantity, price, and user.

* **OrderBook**  
  `src/order_book.cpp`  
  Price time priority order book per symbol. Matching is performed during order insertion. The book invokes a publisher callback to emit acknowledgements (`A`), trades (`T`), and top of book updates (`B`).

* **OrderBookController**  
  `include/controller.h`  
  `src/controller.cpp`  
  Routes parsed `Message` instances to the appropriate per symbol `OrderBook`. The controller receives a publisher callback at construction time and forwards it to the books, allowing multiple outbound messages per inbound event.

* **UDPReceiver**  
  `src/udp_receiver.cpp`  
  Receives UDP packets, splits payloads by CR or LF, and invokes the ingress callback once per non empty line.

* **Main**  
  `src/main.cpp`  
  System wiring. Creates lock free queues for ingress and publishing, constructs the `OrderBookController`, and runs the event, worker, and publisher threads.

* **Testing**  
  Unit tests are located under `tests/`. Google Test is used to validate the CSV parser and controller publishing behavior.

## Building the Project

Ensure CMake is installed, then from the project root:

```bash
mkdir build
cd build
cmake ..
make -j $(nproc)
```

This will compile the source files and generate the executable.

## Running the Project
After building the project, you can run the matching engine using the following command:

```bash
./time-price-matching-engine
```

## Running Tests
From the `build` directory:

```bash
make test
```

## Running Performance Tests

- See the performance tester and instructions in [tools/README_perf.md](tools/README_perf.md) for measuring latency and throughput against the UDP ingress. Use `--app-path` with `rtt` mode to measure end-to-end latency via the application's stdout.

- Performance test sample:
```
$ python3 tools/perf_tester.py --mode rtt --host 127.0.0.1 --port 1234 --rate 10000 --duration 30 --app-path build/bin/app --save-stdout perf.csv
Sent: 299789 packets in 30.000s (avg 9992.97 pkt/s)
Received replies: 299789, lost: 0 (0.00%)
Latency us: min 59.843, p50 286.102, p90 411.034, p99 535.011, max 44016.361
```

## Future tasks and improvements

* Parallelize order book processing by assigning a set of symbols to each thread.
* Modify `ingress_q` and `publish_q` to use fixed size character arrays instead of dynamic strings. This would avoid dynamic allocation and improve cache locality when messages are passed through the SPSC queues. For `ingress_q`, one option would be to use objects of type `Message`, since `symbol` is also modified to a fixed size character arrays or to an unsigned integer.
* In the performance tests, the symbol field is currently used to encode sequence number and timestamp information. As a result, each incoming order is treated as a new symbol and creates a new order book, which negatively impacts latency and predictability. A better approach would be to introduce an additional fixed size character field, for example `text`, in the CSV input to carry sender specific metadata such as sequence number and timestamp. 

## License
This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for more details.