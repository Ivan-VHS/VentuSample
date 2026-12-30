# 500 UAH — budget allocation worksheet

This is an offline planning worksheet, not a live price feed. The default
balanced profile is based on the original local simulator:

| Category | Balanced allocation |
|---|---:|
| Groceries | 280 UAH |
| Transit | 120 UAH |
| Coffee and snack | 50 UAH |
| Household and first aid | 0 UAH |
| Learning and leisure | 0 UAH |
| Reserve | 50 UAH |
| **Total** | **500 UAH** |

## Presets

| Preset | Groceries | Transit | Coffee | Household | Learning | Reserve |
|---|---:|---:|---:|---:|---:|---:|
| balanced | 280 | 120 | 50 | 0 | 0 | 50 |
| survival-batch | 370 | 50 | 0 | 30 | 0 | 50 |
| transit-buffer | 260 | 160 | 0 | 30 | 0 | 50 |
| context-reset | 250 | 80 | 70 | 50 | 0 | 50 |
| household-buffer | 260 | 80 | 0 | 110 | 0 | 50 |
| learning-upgrade | 260 | 80 | 0 | 30 | 80 | 50 |

## Calculate locally

Run the Python tool from the repository root:

```sh
python tools/resource_allocation_500_uah.py
python tools/resource_allocation_500_uah.py --preset transit-buffer
python tools/resource_allocation_500_uah.py --set groceries_core=300 --set transit_pool=100 --json
```

The tool performs arithmetic only. Values are user-selected assumptions, not
current market prices. Confirm local transport, grocery and household costs
before spending. Keep a reserve for price differences and unexpected needs.
