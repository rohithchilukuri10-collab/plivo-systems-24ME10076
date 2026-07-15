# Run Log

## Experiment 1
- **Profile**: profiles/A.json
- **Delay MS**: 40ms
- **Miss %**: 0.0%
- **Overhead**: 1.97x
- **Changes & Why**: Initial implementation utilizing 1-frame piggyback FEC. Current payload and immediate previous payload are packetized together. This completely eliminates single-packet drops under profile A network conditions within the allowed 2.0x bandwidth budget.

## Experiment 2
- **Profile**: profiles/B.json
- **Delay MS**: 60ms
- **Miss %**: 0.4%
- **Overhead**: 1.97x
- **Changes & Why**: Elevated delay bounds to 60ms to absorb high network jitter variations encountered in profile B, preventing deadline violations while keeping buffering overhead low.