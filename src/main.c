#include <stdio.h>
#include <stdlib.h>

// Clears the console screen depending on the operating system
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// Prints a horizontal border line
void printLine(int width) {
    for (int i = 0; i < width; i++) {
        printf("-");
    }
    printf("\n");
}

// Prints two menu cards side-by-side
void printMenuRow(const char* num1, const char* title1, const char* desc1,
                  const char* num2, const char* title2, const char* desc2) {
    printf("+----------------------------------------+  +----------------------------------------+\n");
    printf("| [%s] %-33s |  | [%s] %-33s |\n", num1, title1, num2, title2);
    printf("|      %-33s |  |      %-33s |\n", desc1, desc2);
    printf("+----------------------------------------+  +----------------------------------------+\n\n");
}

// Displays the complete SMARTBASKET Main Menu
void displayMainMenu() {
    clearScreen();
    int totalWidth = 84;

    // Header Section
    printLine(totalWidth);
    printf("%47s\n", "SMARTBASKET");
    printf("%62s\n", "PRODUCT COMPARISON & BUDGET OPTIMIZATION");
    printLine(totalWidth);

    printf("\nMAIN MENU\n\n");

    // Menu Grid (2 Columns x 4 Rows)
    printMenuRow("01", "Product Management", "Add, edit, delete, view",
                 "02", "Search Products", "Linear and Binary Search");

    printMenuRow("03", "Sort Products", "Four sorting algorithms",
                 "04", "Hash Management", "Insert, lookup, delete");

    printMenuRow("05", "Shopping Cart", "Create and manage lists",
                 "06", "Budget Optimizer", "Greedy and Divide-and-Conquer");

    printMenuRow("07", "Algorithm Benchmark", "Performance comparison",
                 "08", "Exit", "Close application");
}

int main() {
    int choice = 0;

    while (1) {
        displayMainMenu();
        printf("Select an option: ");
        
        // Validate integer input
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n'); // Clear invalid input buffer
            choice = 0;
        }

        switch (choice) {
            case 1:
                printf("\n>> Opening Product Management...\n");
                break;
            case 2:
                printf("\n>> Opening Search Products...\n");
                break;
            case 3:
                printf("\n>> Opening Sort Products...\n");
                break;
            case 4:
                printf("\n>> Opening Hash Management...\n");
                break;
            case 5:
                printf("\n>> Opening Shopping Cart...\n");
                break;
            case 6:
                printf("\n>> Opening Budget Optimizer...\n");
                break;
            case 7:
                printf("\n>> Opening Algorithm Benchmark...\n");
                break;
            case 8:
                printf("\nExiting SMARTBASKET. Goodbye!\n");
                return 0;
            default:
                printf("\nInvalid option. Please enter a number between 1 and 8.\n");
                break;
        }

        // Pause before returning to the main menu
        printf("Press Enter to continue...");
        while (getchar() != '\n'); // Flush leftover newline
        getchar();                 // Wait for Enter key
    }

    return 0;
}
