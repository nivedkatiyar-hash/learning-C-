#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>    // Needed for rand() and srand()
#include <ctime>      // Needed for time()
#include <limits>     // Needed for std::numeric_limits
#include <functional> // Needed for std::hash

// Safe integer input helper (prevents infinite loops if letters are typed)
int getSafeInt(const std::string& prompt, int min_val, int max_val) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= min_val && value <= max_val) {
            return value;
        }
        std::cout << "Invalid input. Enter a number between " << min_val << " and " << max_val << ".\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

// Safe decimal input helper (prevents negative bills/payments)
double getSafeDouble(const std::string& prompt, double min_val) {
    double value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= min_val) {
            return value;
        }
        std::cout << "Invalid amount. Enter a number greater than or equal to " << min_val << ".\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

// Struct to hold patient data and masked banking info (CVV is never stored)
struct person {
    std::string name;
    int age;
    std::string address;
    std::string phone_number;
    double balance_owed = 0.0;
    std::string bank_account_name;
    std::string masked_card_number = "None";
};

// Types of accounts
enum accounts {
    ADMIN,
    USER,
    STAFF,
    GUEST
};

// Privilege levels
enum Role {
    ADMIN_PRIVILEGE,
    USER_PRIVILEGE,
    STAFF_PRIVILEGE,
    GUEST_PRIVILEGE
};

// Struct to hold account information and permissions
struct Account {
    std::string username;
    size_t password_hash; // Stores hashed password instead of plaintext
    accounts account_type;
    std::string email;
    std::string phone_number;
    int account_id;
    Role privilege;
    double wallet_balance = 0.0;
};

// Login system function with 3-attempt lockout
bool log_in(const std::vector<Account>& accounts_list, Account& current_user, bool& is_locked_out) {
    int attempts = 0;

    while (attempts < 3) {
        std::string username, password;
        std::cout << "Enter your username: ";
        std::getline(std::cin >> std::ws, username);
        std::cout << "Enter your password: ";
        std::getline(std::cin >> std::ws, password);

        size_t entered_hash = std::hash<std::string>{}(password);

        for (const auto& account : accounts_list) {
            if (account.username == username && account.password_hash == entered_hash) {
                current_user = account;
                return true;
            }
        }

        attempts++;
        std::cout << "Invalid username or password. Attempts left: " << (3 - attempts) << "\n";
    }

    std::cout << "Too many failed attempts! Login locked.\n";
    is_locked_out = true;
    return false;
}

// Account creation function with duplicate check, password policy, and role authorization
Account account_create(const std::vector<Account>& accounts_list) {
    Account new_account;
    std::cout << "=== Create Your Account Please ===\n";

    // 1. Prevent duplicate usernames
    while (true) {
        std::cout << "Enter new username: ";
        std::getline(std::cin >> std::ws, new_account.username);

        bool exists = false;
        for (const auto& acc : accounts_list) {
            if (acc.username == new_account.username) {
                exists = true;
                break;
            }
        }
        if (!exists && !new_account.username.empty()) break;
        std::cout << "Username already taken or empty. Choose another.\n";
    }

    // 2. Enforce minimum password length and hash it
    while (true) {
        std::string raw_password;
        std::cout << "Enter new password (min 6 chars): ";
        std::getline(std::cin >> std::ws, raw_password);
        if (raw_password.length() >= 6) {
            new_account.password_hash = std::hash<std::string>{}(raw_password);
            break;
        }
        std::cout << "Password too short.\n";
    }

    // 3. Validate enum range (0-3) AND gate privileged roles
    int type = getSafeInt("Enter account type (0 = ADMIN, 1 = USER, 2 = STAFF, 3 = GUEST): ", 0, 3);
    if (type == ADMIN || type == STAFF) {
        std::string staff_code;
        std::cout << "Enter hospital authorization code: ";
        std::getline(std::cin >> std::ws, staff_code);
        if (staff_code != "HOSP-2026") {
            std::cout << "Unauthorized! Assigning USER role instead.\n";
            type = USER;
        }
    }
    new_account.account_type = static_cast<accounts>(type);

    std::cout << "Enter your email: ";
    std::getline(std::cin >> std::ws, new_account.email);

    std::cout << "Enter your phone number: ";
    std::getline(std::cin >> std::ws, new_account.phone_number);

    new_account.account_id = rand() % 10000;

    switch (new_account.account_type) {
        case ADMIN:
            new_account.privilege = Role::ADMIN_PRIVILEGE;
            break;
        case USER:
            new_account.privilege = Role::USER_PRIVILEGE;
            new_account.wallet_balance = getSafeDouble("Enter initial wallet deposit ($): ", 0.0);
            break;
        case STAFF:
            new_account.privilege = Role::STAFF_PRIVILEGE;
            break;
        case GUEST:
        default:
            new_account.privilege = Role::GUEST_PRIVILEGE;
            break;
    }

    std::cout << "\nAccount created! Welcome, " << new_account.username
              << " (ID: " << new_account.account_id << ")\n\n";

    return new_account;
}

int main() {
    srand(static_cast<unsigned int>(time(0))); // Ensures random IDs change each run

    std::vector<Account> accounts_list;
    Account current_user;
    bool is_logged_in = false;
    bool is_locked_out = false;

    std::vector<person> people = {
        {"Alice Smith", 30, "123 Main St", "555-0100", 150.0, "Alice Smith", "****-4242"}
    };

    while (true) {
        // 1. Auth Menu
        while (!is_logged_in) {
            std::cout << "\n=== Hospital System ===\n";
            std::cout << "1. Create Account\n";
            std::cout << "2. Log In\n";
            std::cout << "3. Exit\n";
            int auth_choice = getSafeInt("Choose an option: ", 1, 3);

            if (auth_choice == 1) {
                accounts_list.push_back(account_create(accounts_list));
            } else if (auth_choice == 2) {
                if (is_locked_out) {
                    std::cout << "Login is locked due to too many failed attempts.\n";
                } else if (accounts_list.empty()) {
                    std::cout << "No accounts exist yet! Create an account first.\n";
                } else {
                    is_logged_in = log_in(accounts_list, current_user, is_locked_out);
                }
            } else if (auth_choice == 3) {
                std::cout << "Goodbye!\n";
                return 0;
            }
        }

        // 2. Logged-In Portal
        while (is_logged_in) {
            std::cout << "\nYou are logged in as: " << current_user.username
                      << " (Privilege Level: " << current_user.privilege << ")\n";

            // ADMIN AND STAFF MENU
            if (current_user.privilege == Role::ADMIN_PRIVILEGE ||
                current_user.privilege == Role::STAFF_PRIVILEGE) {

                std::cout << "=== Hospital Staff Portal (" << current_user.username << ") ===\n";
                std::cout << "1. Register New Patient\n";
                std::cout << "2. Add Treatment Charge to Patient\n";
                std::cout << "3. View All Patients\n";
                std::cout << "4. Log Out\n";
                int action = getSafeInt("Choose an action: ", 1, 4);

                if (action == 1) {
                    person new_patient;
                    std::cout << "Enter patient full name: ";
                    std::getline(std::cin >> std::ws, new_patient.name);
                    new_patient.age = getSafeInt("Enter age: ", 0, 130);
                    std::cout << "Enter address: ";
                    std::getline(std::cin >> std::ws, new_patient.address);
                    std::cout << "Enter phone number: ";
                    std::getline(std::cin >> std::ws, new_patient.phone_number);

                    people.push_back(new_patient);
                    std::cout << "Patient registered successfully!\n";

                } else if (action == 2) {
                    std::string search_name;
                    std::cout << "Enter patient name to add treatment charge: ";
                    std::getline(std::cin >> std::ws, search_name);

                    bool found = false;
                    for (auto& p : people) {
                        if (p.name == search_name) {
                            double charge = getSafeDouble("Enter treatment charge amount ($): ", 1.0);
                            p.balance_owed += charge;
                            std::cout << "Charge added! New balance owed: $" << p.balance_owed << "\n";
                            found = true;
                            break;
                        }
                    }
                    if (!found) {
                        std::cout << "Patient not found.\n";
                    }

                } else if (action == 3) {
                    std::cout << "\n--- All Patients ---\n";
                    for (const person& p : people) {
                        std::cout << p.name << " | Age: " << p.age
                                  << " | Balance Owed: $" << p.balance_owed;
                        // Only ADMIN sees full address, phone, and masked card info
                        if (current_user.privilege == Role::ADMIN_PRIVILEGE) {
                            std::cout << " | Address: " << p.address
<< " | Phone: " << p.phone_number
<< " | Card: " << p.masked_card_number;
}
std::cout << "\n";
}
} else if (action == 4) {
is_logged_in = false;
std::cout << "Logged out successfully.\n";
}
}
// USER (PATIENT) MENU
else if (current_user.privilege == Role::USER_PRIVILEGE) {
std::cout << "=== Hospital User Portal (" << current_user.username << ") ===\n";
std::cout << "1. View Your Patient Record & Wallet Balance\n";
std::cout << "2. Pay Hospital Bill\n";
std::cout << "3. Log Out\n";
int action = getSafeInt("Choose an action: ", 1, 3);
if (action == 1) {
std::cout << "Wallet Balance: $" << current_user.wallet_balance << "\n";
bool found = false;
for (const person& p : people) {
if (p.name == current_user.username) {
std::cout << "Patient: " << p.name << " | Age: " << p.age
<< " | Balance Owed: $" << p.balance_owed
<< " | Card on File: " << p.masked_card_number << "\n";
found = true;
}
}
if (!found) {
std::cout << "No patient record found under your name.\n";
}
} else if (action == 2) {
bool found = false;
for (auto& p : people) {
if (p.name == current_user.username) {
found = true;
std::cout << "Bill Owed: $" << p.balance_owed
<< " | Wallet Balance: $" << current_user.wallet_balance << "\n";
if (p.balance_owed <= 0) {
std::cout << "You have no balance owed!\n";
break;
}
double pay = getSafeDouble("Enter payment amount ($): ", 1.0);
if (pay <= current_user.wallet_balance && pay <= p.balance_owed) {
current_user.wallet_balance -= pay;
p.balance_owed -= pay;
std::cout << "Payment successful! Remaining bill: $" << p.balance_owed << "\n";
} else {
std::cout << "Invalid payment amount or insufficient wallet funds.\n";
}
break;
}
}
if (!found) {
std::cout << "No patient record found under your name.\n";
}
} else if (action == 3) {
// Save updated wallet balance back into accounts_list
for (auto& acc : accounts_list) {
if (acc.account_id == current_user.account_id) {
acc.wallet_balance = current_user.wallet_balance;
}
}
is_logged_in = false;
std::cout << "Logged out successfully.\n";
}
}
// GUEST MENU
else {
std::cout << "=== Hospital Visitor Portal ===\n";
std::cout << "1. View Public Directory (Names Only)\n";
std::cout << "2. Log Out\n";
int action = getSafeInt("Choose an action: ", 1, 2);
if (action == 1) {
for (const person& p : people) {
std::cout << "Patient: " << p.name << " [Confidential Info Hidden]\n";
}
} else if (action == 2) {
is_logged_in = false;
std::cout << "Logged out successfully.\n";
}
}
}
}
return 0;
}