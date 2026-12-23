/* Local classroom simulation. No real identity, funds, network, or persistence. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <errno.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define MAX_ACCOUNTS 64
#define NAME_SIZE 50
#define PASS_SIZE 129
#define MAX_CENTS INT64_C(1000000000)
#define START_CENTS INT64_C(100000)
#define ITERATIONS 600000

typedef struct {
    char name[NAME_SIZE];
    unsigned char salt[16];
    unsigned char hash[32];
    int64_t balance;
} Account;

static Account accounts[MAX_ACCOUNTS];
static size_t count;

static int read_line(const char *prompt, char *output, size_t capacity) {
    fputs(prompt, stdout);
    if (!fgets(output, (int)capacity, stdin)) return 0;
    size_t length = strlen(output);
    if (length && output[length - 1] == '\n') {
        output[length - 1] = '\0';
        return 1;
    }
    int c = getchar();
    if (c == '\n' || c == EOF) return 1;
    while (c != '\n' && c != EOF) c = getchar();
    output[0] = '\0';
    puts("Input too long.");
    return -1;
}

static Account *lookup(const char *name) {
    for (size_t i = 0; i < count; i++)
        if (strcmp(accounts[i].name, name) == 0) return &accounts[i];
    return NULL;
}

static int hash_password(const char *password, const unsigned char salt[16],
                         unsigned char hash[32]) {
    return PKCS5_PBKDF2_HMAC(password, (int)strlen(password), salt, 16,
                            ITERATIONS, EVP_sha256(), 32, hash);
}

static void create_account(void) {
    char name[NAME_SIZE], password[PASS_SIZE];
    if (count == MAX_ACCOUNTS) { puts("Demo capacity reached."); return; }
    if (read_line("Demo alias: ", name, sizeof(name)) != 1 || !*name || lookup(name)) {
        puts("Invalid or duplicate alias."); return;
    }
    if (read_line("Demo passphrase (do not reuse real passwords): ", password, sizeof(password)) != 1
        || strlen(password) < 12) {
        puts("Use a synthetic passphrase of at least 12 characters.");
        OPENSSL_cleanse(password, sizeof(password)); return;
    }
    Account *account = &accounts[count];
    if (RAND_bytes(account->salt, sizeof(account->salt)) != 1 ||
        hash_password(password, account->salt, account->hash) != 1) {
        puts("Unable to create demo account.");
        OPENSSL_cleanse(password, sizeof(password)); return;
    }
    OPENSSL_cleanse(password, sizeof(password));
    memcpy(account->name, name, strlen(name) + 1);
    account->balance = START_CENTS;
    count++;
    puts("Demo account created with 100000 simulated cents.");
}

static Account *login(void) {
    static unsigned failed_attempts = 0;
    if (failed_attempts >= 5) { puts("Demo login paused until restart."); return NULL; }
    char name[NAME_SIZE], password[PASS_SIZE];
    unsigned char hash[32], dummy_salt[16] = {0};
    if (read_line("Alias: ", name, sizeof(name)) != 1) return NULL;
    if (read_line("Passphrase: ", password, sizeof(password)) != 1) {
        OPENSSL_cleanse(password, sizeof(password)); return NULL;
    }
    Account *account = lookup(name);
    int ok = hash_password(password, account ? account->salt : dummy_salt, hash);
    OPENSSL_cleanse(password, sizeof(password));
    int valid = ok == 1 && account && CRYPTO_memcmp(hash, account->hash, sizeof(hash)) == 0;
    OPENSSL_cleanse(hash, sizeof(hash));
    if (!valid) { failed_attempts++; puts("Invalid credentials."); return NULL; }
    failed_attempts = 0;
    return account;
}

static int parse_amount(const char *input, int64_t *amount) {
    if (!*input) return 0;
    for (const char *p = input; *p; p++) if (*p < '0' || *p > '9') return 0;
    errno = 0;
    char *end;
    intmax_t parsed = strtoimax(input, &end, 10);
    if (errno || *end || parsed <= 0 || parsed > MAX_CENTS) return 0;
    *amount = (int64_t)parsed;
    return 1;
}

static void transfer(Account *sender) {
    char name[NAME_SIZE], raw[64];
    int64_t amount;
    if (read_line("Recipient alias: ", name, sizeof(name)) != 1 ||
        read_line("Amount in simulated cents: ", raw, sizeof(raw)) != 1) return;
    Account *recipient = lookup(name);
    if (!recipient || recipient == sender || !parse_amount(raw, &amount) ||
        amount > sender->balance || recipient->balance > MAX_CENTS - amount) {
        puts("Transfer rejected."); return;
    }
    sender->balance -= amount;
    recipient->balance += amount;
    puts("Simulated transfer completed.");
}

int main(void) {
    puts("CLASSROOM BANK SIMULATION. No real money or personal information. Data disappears on exit.");
    char choice[16];
    Account *session = NULL;
    for (;;) {
        if (!session) {
            int result = read_line("1 Create demo account | 2 Login | 3 Exit > ", choice, sizeof(choice));
            if (!result) break;
            if (result < 0) continue;
            if (!strcmp(choice, "1")) create_account();
            else if (!strcmp(choice, "2")) session = login();
            else if (!strcmp(choice, "3")) break;
        } else {
            int result = read_line("1 Balance | 2 Transfer | 3 Logout | 4 Exit > ", choice, sizeof(choice));
            if (!result) break;
            if (result < 0) continue;
            if (!strcmp(choice, "1")) printf("Simulated balance: %" PRId64 " cents\n", session->balance);
            else if (!strcmp(choice, "2")) transfer(session);
            else if (!strcmp(choice, "3")) session = NULL;
            else if (!strcmp(choice, "4")) break;
        }
    }
    OPENSSL_cleanse(accounts, sizeof(accounts));
    return 0;
}
