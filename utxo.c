#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

#define MAX_UTXOS 1000
#define ADDRESS_LEN 64

typedef struct {
    unsigned int tx_id;
    char address[ADDRESS_LEN];
    double amount;
    bool spent;
} UTXO;

typedef struct {
    UTXO utxos[MAX_UTXOS];
    int count;
    unsigned int next_tx_id;
} UTXOSet;

// Initialize the UTXO set
void init_utxo_set(UTXOSet *set) {
    set->count = 0;
    set->next_tx_id = 1;
}

// Add a new UTXO to the set
int add_utxo(UTXOSet *set, const char *address, double amount) {
    if (set->count >= MAX_UTXOS) {
        printf("Error: UTXO set is full\n");
        return -1;
    }

    UTXO *utxo = &set->utxos[set->count];
    utxo->tx_id = set->next_tx_id++;
    strncpy(utxo->address, address, ADDRESS_LEN - 1);
    utxo->address[ADDRESS_LEN - 1] = '\0';
    utxo->amount = amount;
    utxo->spent = false;

    printf("Created UTXO #%u: %.2f to %s\n", utxo->tx_id, amount, address);
    set->count++;

    return utxo->tx_id;
}

// Get total balance for an address
double get_balance(UTXOSet *set, const char *address) {
    double balance = 0.0;
    for (int i = 0; i < set->count; i++) {
        if (!set->utxos[i].spent && strcmp(set->utxos[i].address, address) == 0) {
            balance += set->utxos[i].amount;
        }
    }
    return balance;
}

// Display all unspent UTXOs for an address
void display_utxos(UTXOSet *set, const char *address) {
    printf("\nUnspent UTXOs for %s:\n", address);
    printf("%-10s %-15s\n", "TX ID", "Amount");
    printf("---------------------------\n");

    int found = 0;
    for (int i = 0; i < set->count; i++) {
        if (!set->utxos[i].spent && strcmp(set->utxos[i].address, address) == 0) {
            printf("%-10u %.2f\n", set->utxos[i].tx_id, set->utxos[i].amount);
            found++;
        }
    }

    if (found == 0) {
        printf("No unspent UTXOs found.\n");
    }
    printf("Total balance: %.2f\n\n", get_balance(set, address));
}

// Display all UTXOs in the system
void display_all_utxos(UTXOSet *set) {
    printf("\nAll UTXOs in the system:\n");
    printf("%-10s %-20s %-15s %-10s\n", "TX ID", "Address", "Amount", "Status");
    printf("--------------------------------------------------------\n");

    for (int i = 0; i < set->count; i++) {
        printf("%-10u %-20s %-15.2f %-10s\n",
               set->utxos[i].tx_id,
               set->utxos[i].address,
               set->utxos[i].amount,
               set->utxos[i].spent ? "SPENT" : "UNSPENT");
    }
    printf("\n");
}

// Initiate a transaction
bool make_transaction(UTXOSet *set, const char *sender, const char *receiver, double amount) {
    printf("\n=== Initiating Transaction ===\n");
    printf("From: %s\n", sender);
    printf("To: %s\n", receiver);
    printf("Amount: %.2f\n\n", amount);

    if (amount <= 0) {
        printf("Error: Amount must be positive\n");
        return false;
    }

    // Check sender's balance
    double sender_balance = get_balance(set, sender);
    if (sender_balance < amount) {
        printf("Error: Insufficient balance. Available: %.2f, Required: %.2f\n",
               sender_balance, amount);
        return false;
    }

    // Select UTXOs to cover the amount (simple greedy selection)
    int selected_indices[MAX_UTXOS];
    int selected_count = 0;
    double selected_total = 0.0;

    printf("Selecting UTXOs to spend:\n");
    for (int i = 0; i < set->count && selected_total < amount; i++) {
        if (!set->utxos[i].spent && strcmp(set->utxos[i].address, sender) == 0) {
            selected_indices[selected_count++] = i;
            selected_total += set->utxos[i].amount;
            printf("  - UTXO #%u: %.2f\n", set->utxos[i].tx_id, set->utxos[i].amount);
        }
    }

    printf("Total input: %.2f\n\n", selected_total);

    // Mark selected UTXOs as spent
    printf("Marking UTXOs as spent:\n");
    for (int i = 0; i < selected_count; i++) {
        set->utxos[selected_indices[i]].spent = true;
        printf("  - UTXO #%u marked as SPENT\n", set->utxos[selected_indices[i]].tx_id);
    }

    // Create new UTXO for receiver
    printf("\nGenerating new UTXOs:\n");
    add_utxo(set, receiver, amount);

    // Create change UTXO if necessary
    double change = selected_total - amount;
    if (change > 0.0001) {  // Small threshold to handle floating point
        printf("Change: %.2f\n", change);
        add_utxo(set, sender, change);
    }

    printf("\n=== Transaction Complete ===\n\n");
    return true;
}

// Interactive menu
void print_menu(void) {
    printf("\n===== UTXO Simulator Menu =====\n");
    printf("1. Add initial UTXO (mint coins)\n");
    printf("2. Make transaction\n");
    printf("3. Check balance\n");
    printf("4. View UTXOs for address\n");
    printf("5. View all UTXOs\n");
    printf("6. Exit\n");
    printf("Choice: ");
}

int main(void) {
    UTXOSet utxo_set;
    init_utxo_set(&utxo_set);

    printf("=================================\n");
    printf("   UTXO Blockchain Simulator\n");
    printf("=================================\n");

    // Add some initial UTXOs for demonstration
    printf("\nInitializing with sample UTXOs...\n");
    add_utxo(&utxo_set, "alice", 50.0);
    add_utxo(&utxo_set, "alice", 30.0);
    add_utxo(&utxo_set, "bob", 20.0);

    int choice;
    char sender[ADDRESS_LEN], receiver[ADDRESS_LEN];
    double amount;

    while (1) {
        print_menu();
        if (scanf("%d", &choice) != 1) {
            // Clear invalid input
            while (getchar() != '\n');
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        switch (choice) {
            case 1:
                printf("Enter address: ");
                scanf("%63s", receiver);
                printf("Enter amount: ");
                scanf("%lf", &amount);
                add_utxo(&utxo_set, receiver, amount);
                break;

            case 2:
                printf("Enter sender address: ");
                scanf("%63s", sender);
                printf("Enter receiver address: ");
                scanf("%63s", receiver);
                printf("Enter amount: ");
                scanf("%lf", &amount);
                make_transaction(&utxo_set, sender, receiver, amount);
                break;

            case 3:
                printf("Enter address: ");
                scanf("%63s", sender);
                printf("Balance for %s: %.2f\n", sender, get_balance(&utxo_set, sender));
                break;

            case 4:
                printf("Enter address: ");
                scanf("%63s", sender);
                display_utxos(&utxo_set, sender);
                break;

            case 5:
                display_all_utxos(&utxo_set);
                break;

            case 6:
                printf("Exiting UTXO Simulator. Goodbye!\n");
                return 0;

            default:
                printf("Invalid choice. Please try again.\n");
        }
    }

    return 0;
}
