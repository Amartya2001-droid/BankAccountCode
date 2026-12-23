# BankAccountCode

A **local classroom simulation**, not a banking product. It handles simulated
balances in integer cents, with per-session demo account authentication. Do not
enter personal information, real passwords, or real funds. All data is in memory
and discarded on exit; the app does not open or migrate legacy account files.

Build with a C17 compiler and OpenSSL development libraries:

```sh
cc -std=c17 -Wall -Wextra -Werror BankAccountCode.c -lcrypto -o bank-demo
./bank-demo
python3 -m unittest discover -s tests -v
```

Each demo account starts with 100000 synthetic cents. Authentication is limited
to five consecutive failures per program run, and passwords use salted
PBKDF2-SHA256. Transfers are attributed to the logged-in account, reject unknown
recipients, self-transfers, invalid/negative amounts, and insufficient funds.
This is not production banking authentication or a persistent ledger.

Older executables and plaintext file formats are not supported. If any real
password was entered into an older version, change it wherever it was reused.
