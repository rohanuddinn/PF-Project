/*
============================================================================
 PAKISTAN TOURISM MANAGEMENT SYSTEM  (Final Project)
============================================================================
 GROUP MEMBERS:
     1. Syed Muhammad Mustafa (26k-0992)
     2. Muhammad Umer Masood  (26k-0984)
     3. Muhammad Rohan Uddin  (26k-1002)
 WHAT THE PROGRAM DOES
     A console program for a travel company. A customer can look at 14
     Pakistani destinations, buy a ready-made tour package or build a custom
     trip, and receive a booking receipt with the total cost.
 FEATURES
     Open to everyone:
         1. View destinations          5. Budget filter (hotel price)
         2. View ready-made packages   6. Search a booking (ID + phone)
         3. Book a ready-made package
         4. Create a custom package
     Admin only (password protected):
         7. View all bookings          9. View revenue report
         8. Cancel a booking

 HOW THE COST OF A TRIP IS CALCULATED  (see calculateCost)
     1. For every city:  hotel price x days spent there
                         + activities cost + transport cost   (per person)
     2. Multiply by the number of persons.
     3. Peak season adds 25% to the price.
     4. Discounts (in percent) are added together and then subtracted:
            package discount (0 for a custom trip)
            + 5% if 5 to 9 persons, or + 10% if 10 or more persons
 DATA STORAGE
     Every thing is stored in separate files named "booking.dat"
     and "receipt".txt" , so that the bookings are not lost when 
     the program ends 
*/

#include <stdio.h>      
#include <string.h>  
#include <ctype.h> 

#define MAX_BOOKINGS 100            
#define ADMIN_PASSWORD "admin123"   /* password for the admin-only options */

#define DATA_FILE "bookings.dat"       
#define RECEIPT_FILE "receipts.txt"    


//    DATA STRUCTURES
/*============================================================================ */

/* One tourist destination (a Pakistani city). All prices are in Rs. */
struct destinations {
    int id;                 
    char name[30];          /* city name */
    float hotel;            /* hotel cost per night, per person */
    float activities;       /* sightseeing cost and etc. (once per city, per person) */
    float transport;        /* transport cost (once per city, per person) */
    char details[80];       /* what tourists can see and do */
};

/* A ready-made package: a fixed route, fixed number of days and a discount. */
struct package {
    int id;                 
    char name[40];          /* package name */
    int numCities;          /* how many cities are in the route */
    int cities[12];         
    int days;               
    float discount;         
};

/* One customer booking (either a ready-made package or a custom trip). */
struct booking {
    int id;                 /* unique booking ID given by the system */
    char name[30];          
    char phone[15];        
    char travelDate[11];     
    int packageID;          
    int numCities;          
    int cities[12];         
    int days;               
    int persons;            
    int season;             
    float total;           
};


/* ============================================================================
 *  PROGRAM DATA (stored while the program is running)
 * ============================================================================ */

/* The 14 destinations. Fields in order: id, name, hotel, activities,
 * transport, details. */
struct destinations dest[14] = {
    {1, "Islamabad",     6000, 2000, 3000, "Faisal Mosque, Daman-e-Koh, Pakistan Monument"},
    {2, "Lahore",        5000, 2000, 3000, "Badshahi Mosque, Lahore Fort, Food Street"},
    {3, "Murree",        6500, 1500, 2500, "Mall Road, Patriata chairlift, Pindi Point"},
    {4, "Skardu",        8500, 4000, 7500, "Shangrila Resort, Deosai Plains, Kachura Lake"},
    {5, "Hunza",         8000, 4000, 7000, "Baltit Fort, Attabad Lake, Eagle's Nest"},
    {6, "Naran",         7000, 3000, 4500, "Saif-ul-Malook Lake, Kaghan Valley, Lalazar"},
    {7, "Swat",          6500, 2500, 4000, "Malam Jabba, Fizagat Park, Kalam Valley"},
    {8, "Karachi",       7000, 2500, 5000, "Clifton Beach, Mohatta Palace, Quaid Mausoleum"},
    {9, "Peshawar",      5500, 1800, 2500, "Bala Hisar Fort, Qissa Khwani Bazaar, Mahabat Khan Mosque"},
    {10, "Abbottabad",   5800, 1700, 2600, "Thandiani, Ilyasi Masjid, Shimla Hill"},
    {11, "Muzaffarabad", 6200, 2000, 3200, "Red Fort, Pir Chinasi, Neelum Valley gateway"},
    {12, "Gilgit",       8200, 3800, 6500, "Naltar Valley, Kargah Buddha, KKH view points"},
    {13, "Quetta",       8500, 2200, 3200, "Hanna Lake, Quaid-e-Azam Residency, Chiltan Hills"},
    {14, "Chitral",      9000, 3500, 6000, "Kalash Valley, Chitral Fort, Shandur Pass"}
};
int destcount = 14;         /* how many destinations are stored */


/* The 3 ready-made packages. Fields in order: id, name, numCities,
 * cities (destination IDs), days, discount (%). */
struct package pack[4] = {
    {1, "Northern Escapes",     4, {1, 3, 6, 12},             5,  5},
    {2, "Mountains and Lakes",  4, {5, 6, 4, 7},              9,  8},
    {3, "Grand Pakistan",       7, {2, 1, 3, 6, 5, 7, 14},   12, 10},
    {4, "Coastal Adventure",    3, {8, 2, 9},                 7,  6}
};
int packcount = 4;          /* how many packages are stored */



/* All the bookings made while the program is running. */
struct booking book[MAX_BOOKINGS];
int bookcount = 0;          /* how many bookings exist now */
int nextID = 1;             /* ID that the next booking will receive */



//  Writes all bookings to the binary file bookings.dat.
void saveBookings() {
    FILE *fp = fopen(DATA_FILE, "wb");
    if (fp == NULL) {                         /* the file could not be opened */
        printf("Warning: bookings could not be saved to the file.\n");
        return;
    }

    fwrite(&bookcount, sizeof(int), 1, fp);   /* how many bookings follow */
    fwrite(&nextID, sizeof(int), 1, fp);      /* so IDs continue after restart */
    fwrite(book, sizeof(struct booking), bookcount, fp);   /* all bookings at once */

    fclose(fp);                              
}


// Reads the bookings back from bookings.dat when the program starts
void loadBookings() {
    int count, next;
    FILE *fp = fopen(DATA_FILE, "rb");

    if (fp == NULL) {
        return;                               /* no file yet first run */
    }

    //  Read in the same order they were written
    if (fread(&count, sizeof(int), 1, fp) == 1 &&
        fread(&next, sizeof(int), 1, fp) == 1 &&
        count >= 0 && count <= MAX_BOOKINGS &&
        fread(book, sizeof(struct booking), count, fp) == (size_t)count) {

        bookcount = count;
        nextID = next;
        printf("Loaded %d saved booking(s) from file.\n", bookcount);
    }

    fclose(fp);
}


// Adds one line about a booking to the text file receipts.txt.
void saveReceiptToFile(int b) {
    FILE *fp = fopen(RECEIPT_FILE, "a");
    if (fp == NULL) {
        return;
    }

    /* fprintf works exactly like printf, but writes into the file */
    fprintf(fp, "Booking %d | %s | %s | Travel Date: %s | %d days | %d persons | Rs. %.0f\n",
        book[b].id, book[b].name, book[b].phone,
        book[b].travelDate, book[b].days,
        book[b].persons, book[b].total);

    fclose(fp);
}


 /*readnumber
 Reads a whole number from the user and keeps asking until the input is taken
 returns: the valid number entered by the user  */
 
int readnumber(int min, int max) {
    char text[20];
    int i, number, valid;

    while (1) {
        scanf("%19s", text);          
        valid = 1;                    //assume the input is good, then check 
        number = 0;

        /* Go through the text one character at a time. */
        for (i = 0; text[i] != '\0'; i++) {
            if (text[i] >= '0' && text[i] <= '9') {
                /* Digit: build the number. Example: "42"-> 4, then 4*10+2 = 42 */
                number = number * 10 + (text[i] - '0');
            } else {
                valid = 0;            /* found a letter or symbol */
            }
        }

        //After the loop,i is the length of the text. 
        if (valid == 0 || i > 6) {    /* not all digits, or too long */
            printf("INVALID! Numbers only. Enter a number from %d to %d: ", min, max);
        }
        else if (number < min || number > max) {
            printf("INVALID! Enter a number from %d to %d: ", min, max);
        }
        else {
            return number;           
        }
    }
}


/* ============================================================================
 *  DESTINATIONS AND COST CALCULATION
 * ============================================================================ */


/*showdestinations
Prints a table of all destinations with their hotel, activities and
transport prices.
 */
void showdestinations() {
    int i;

    printf("\n==================================== T O U R I S T   D E S T I N A T I O N S =====================================\n");
    printf("%-4s %-14s %12s %12s %12s  %s\n",
           "ID", "CITY", "HOTEL/NIGHT", "ACTIVITIES", "TRANSPORT", "DETAILS");
    printf("------------------------------------------------------------------------------------------------------------------\n");

    for (i = 0; i < destcount; i++) {
        printf("%-4d %-14s %12.0f %12.0f %12.0f  %s\n",
               dest[i].id, dest[i].name, dest[i].hotel,
               dest[i].activities, dest[i].transport,
               dest[i].details);
    }

    printf("(All prices are in Rs. per person)\n");
}


  /*calculateCost
  Works out the final price of a trip 
    cities[]: destination IDs of the route
    n: number of cities in the route
    days: total days of the whole trip
    persons: number of travellers
    season: 1 = off-peak, 2 = peak (+25%)
    packDiscount: package discount in percent (0 for a custom trip)
    returns: the total cost for all persons, after discount
 */
 
float calculateCost(int cities[], int n, int days, int persons,
                    int season, int packDiscount) {
    int i, index;
    float perPerson = 0;
    float d = days;
    float daysPerCity = d / n;        /* average days spent in each city */

    float total;
    int discount;

    /*cost for ONE person, city by city. */
    for (i = 0; i < n; i++) {
        index = cities[i] - 1;        /* city ID 1 is stored at position 0 */

        perPerson += dest[index].hotel * daysPerCity;   /* hotel for the days spent here */
        perPerson += dest[index].activities;            /* paid once per city */
        perPerson += dest[index].transport;             /* paid once per city */
    }

    /*cost for all persons. */
    total = perPerson * persons;

    /*25 percent more on the price in peak season. */
    if (season == 2) {
        total = total * 1.25;
    }

    /*discounts. The group discount is added to the package discount. */
    discount = packDiscount;
    if (persons >= 10) {
        discount += 10;               /* 10 or more persons: extra 10% */
    }
    else if (persons >= 5) {
        discount += 5;                /* 5 to 9 persons: extra 5% */
    }
    total = total - total * discount / 100;

    return total;
}


/* ============================================================================
 *  BOOKING RECEIPT AND CUSTOMER DETAILS
 * ============================================================================ */

/*
printReceipt
Prints the receipt of one booking.

b : the POSITION of the booking inside the book[] array
(this is not the same as the booking ID)
 */
void printReceipt(int b) {
    int i;

    printf("\n==========================================\n");
    printf("            BOOKING RECEIPT\n");
    printf("==========================================\n");
    printf("Booking ID : %d\n", book[b].id);
    printf("Customer   : %s\n", book[b].name);
    printf("Phone      : %s\n", book[b].phone);
    printf("Travel Date: %s\n", book[b].travelDate);

    /* packageID 0 means custom otherwise it is the package number (1 to 4). */
    if (book[b].packageID == 0) {
        printf("Package    : Custom package\n");
    } else {
        printf("Package    : %s\n", pack[book[b].packageID - 1].name);
    }

    /* Print the route as: City -> City -> City */
    printf("Route      : ");
    for (i = 0; i < book[b].numCities; i++) {
        printf("%s", dest[book[b].cities[i] - 1].name);
        if (i < book[b].numCities - 1) {
            printf(" -> ");          
        }
    }
    printf("\n");

    printf("Days       : %d\n", book[b].days);
    printf("Persons    : %d\n", book[b].persons);

    if (book[b].season == 1) {
        printf("Season     : Normal\n");
    } else {
        printf("Season     : Peak\n");
    }

    printf("------------------------------------------\n");
    printf("Per person : Rs. %.0f\n", book[b].total / book[b].persons);
    printf("TOTAL COST : Rs. %.0f\n", book[b].total);
    printf("==========================================\n");
}


/*This function is made to validate the date entered by the user
if a user enter the wrong date it will show error*/

int validDate(char date[]) {
    int day, month, year;

    if (strlen(date) != 10)
        return 0;

    if (date[2] != '-' || date[5] != '-')
        return 0;

    if (sscanf(date, "%2d-%2d-%4d", &day, &month, &year) != 3)
        return 0;

    if (year < 2026 || month < 1 || month > 12)
        return 0;

    if (day < 1)
        return 0;

    if (month == 2) {
        int maxDays = 28;

        if (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0))
            maxDays = 29;

        if (day > maxDays)
            return 0;
    }
    else if (month == 4 || month == 6 || month == 9 || month == 11) {
        if (day > 30)
            return 0;
    }
    else if (day > 31) {
        return 0;
    }

    return 1;
}

/*this function is used to validate the name so that user only type the alphabets*/
int validName(char name[]) {
    int i, hasLetter = 0;

    for (i = 0; name[i] != '\0'; i++) {

        if (isalpha((unsigned char)name[i])) {
            hasLetter = 1;
        }
        else if (name[i] != ' ') {
            return 0;
        }
    }

    return hasLetter;
}

/*this function is used to validate the phone number so it only takes the number in positive*/
int validPhone(char phone[]) {
    int i, positive = 0;

    for (i = 0; phone[i] != '\0'; i++) {

        if (!isdigit((unsigned char)phone[i])) {
            return 0;
        }

        if (phone[i] != '0') {
            positive = 1;
        }
    }

    return positive;
}

/*
askCustomerDetails
Asks for the name, phone, number of persons and season of the booking that
is currently being made
Used by both ready-made and custom bookings.
 */
void askCustomerDetails() {

    do {
        printf("Customer name (e.g. Ali Khan): ");
        scanf(" %29[^\n]", book[bookcount].name);

        if (validName(book[bookcount].name) == 0) {
            printf("Invalid name! Alphabets only.\n");
        }

    } while (validName(book[bookcount].name) == 0);


    do {
        printf("Phone Number: ");
        scanf("%14s", book[bookcount].phone);

        if (validPhone(book[bookcount].phone) == 0) {
            printf("Invalid phone number! Digits only and greater than zero.\n");
        }

    } while (validPhone(book[bookcount].phone) == 0);


    do {
        printf("Enter Travel Date (DD-MM-YYYY): ");
        scanf("%10s", book[bookcount].travelDate);

        if (validDate(book[bookcount].travelDate) == 0) {
            printf("Invalid date! Please enter a valid date.\n");
        }

    } while (validDate(book[bookcount].travelDate) == 0);


    printf("Number of persons (1-50): ");
    book[bookcount].persons = readnumber(1, 50);

    printf("Season (1=off peak, 2=peak): ");
    book[bookcount].season = readnumber(1, 2);
}

/*
finishBooking
Completes the booking that is being made: gives it an ID, calculates the
cost, counts it as a real booking, and prints the receipt.

packDiscount : package discount in percent (0 for a custom trip)
 */
void finishBooking(int packDiscount) {
    int b = bookcount;                /* position of the new booking */

    book[b].id = nextID;
    book[b].total = calculateCost(book[b].cities, book[b].numCities,
                                  book[b].days, book[b].persons,
                                  book[b].season, packDiscount);
    nextID = nextID + 1;              /* the next booking gets a new ID */
    bookcount = bookcount + 1;         /* from now on, this booking exists */
    saveBookings();
    saveReceiptToFile(b);
    printReceipt(b); 
}


/*============================================================================
  READY-MADE PACKAGES
  ============================================================================*/

/*
showPackages
Prints all ready-made packages with their days, discount and route.
 */
void showPackages() {
    int i, j;

    printf("\n=============== READY-MADE PACKAGES ===============\n");
    for (i = 0; i < packcount; i++) {
        printf("\n%d. %s  (%d days, %.0f%% package discount)\n",
               pack[i].id, pack[i].name, pack[i].days, pack[i].discount);
        printf("   Route: ");
        for (j = 0; j < pack[i].numCities; j++) {
            printf("%s", dest[pack[i].cities[j] - 1].name);
            if (j < pack[i].numCities - 1) {
                printf(" -> ");
            }
        }
        printf("\n");
    }
}

/*
 * bookPackage
 * Books one of the ready-made packages: the customer chooses a package, then
 * enters his details, and gets a receipt.
 */
void bookPackage() {
    int i, choice;

    /* Stop if there is no space left for another booking. */
    if (bookcount >= MAX_BOOKINGS) {
        printf("Booking list is full!\n");
        return;
    }

    showPackages();
    printf("\nEnter package number (1-%d): ", packcount);
    choice = readnumber(1, packcount);
    choice = choice - 1;              /* package 1 is stored at position 0 */

    /* Copy the package details into the new booking */
    book[bookcount].packageID = pack[choice].id;
    book[bookcount].numCities = pack[choice].numCities;
    book[bookcount].days = pack[choice].days;
    for (i = 0; i < pack[choice].numCities; i++) {
        book[bookcount].cities[i] = pack[choice].cities[i];
    }

    askCustomerDetails();
    finishBooking(pack[choice].discount);   /* the package gives its own discount */

}


/*============================================================================
   CUSTOM PACKAGE
  ============================================================================*/

/*
customPackage
Lets the customer build his own trip,he chooses how many cities (1 to 6),
which cities, and how many days. There is no package discount for a custom
trip.
 */
void customPackage() {
    int i, j, n, id, ok;

    /* Stop if there is no space left for another booking. */
    if (bookcount >= MAX_BOOKINGS) {
        printf("Booking list is full!\n");
        return;
    }

    printf("\n=============== CREATE YOUR OWN PACKAGE ===============\n");
    showdestinations();

    printf("\nHow many cities do you want to visit (1-6)? ");
    n = readnumber(1, 6);

    /* Choose each city */
    for (i = 0; i < n; i++) {
        ok = 0;
        while (ok == 0) {             /* repeat until a valid, new city is chosen */
            printf("Enter city ID #%d: ", i + 1);
            id = readnumber(1, destcount);
            ok = 1;               /* assume it is fine, then check */

            /* check: the city must not be chosen before */
            for (j = 0; j < i; j++) {
                if (book[bookcount].cities[j] == id) {
                    printf("You already chose that city.\n");

                    ok = 0;
                }
            }
        }

        book[bookcount].cities[i] = id;

    }

    /* At least 1 day per city, max 30 days in total. */
    printf("Total days of the trip (%d-30): ", n);
    book[bookcount].days = readnumber(n, 30);

    book[bookcount].packageID = 0;        /* 0 means custom package */
    book[bookcount].numCities = n;

    askCustomerDetails();
    finishBooking(0);  /* no package discount for custom trips */

}


/* ============================================================================
   BOOKINGS - VIEW, SEARCH, CANCEL
  ============================================================================ */

/*
  viewBookings   (admin only)
  Prints a table of all bookings with the total number of bookings and the
  total revenue.
 
 */
void viewBookings() {
    int i;
    float revenue = 0;                /* meant to hold the sum of all totals */

    if (bookcount == 0) {
        printf("\nNo bookings yet.\n");
        return;
    }

    printf("\n==================== ALL BOOKINGS ====================\n");
    printf("\n==================== ALL BOOKINGS ====================\n");
    printf("%-4s %-22s %-10s %-5s %-8s %s\n", "ID", "Name", "Type", "Days", "Persons", "Total");
    printf("----------------------------------------------------------------\n");

    for (i = 0; i < bookcount; i++) {
        revenue = revenue + book[i].total;
        printf("%-4d %-22s %-10s %-5d %-8d Rs. %.0f\n",
               book[i].id,
               book[i].name,
               book[i].packageID == 0 ? "Custom" : "Package",
               book[i].days,
               book[i].persons,
               book[i].total);
    }

    printf("----------------------------------------------------------------\n");
    printf("Total bookings: %d\n", bookcount);
    printf("Total revenue : Rs. %.0f\n", revenue);
}

/*
  searchBooking
  Finds a booking and prints its receipt. The customer must give both the
  booking ID and the phone number used for it
 */
void searchBooking() {
    int id, i;
    int found = 0;                    /* becomes 1 if a match is found */
    char phone[15];

    printf("Enter booking ID to search: ");
    id = readnumber(1, 100000);

    printf("Enter the phone number used for the booking: ");
    scanf("%14s", phone);


    for (i = 0; i < bookcount; i++) {
        if (book[i].id == id && strcmp(book[i].phone, phone) == 0) {
            printReceipt(i);
            found = 1;
        }
    }
    if (found == 0) {
        printf("No booking found with that ID and phone number\n");
    }
}

/*
  cancelBooking   (admin only)
  Deletes the booking with the given ID. Later bookings are moved one place to
  the left to fill the gap. Booking IDs are never reused.
 */
void cancelBooking() {
    int id, i, j;
    int found = 0;                    /* becomes 1 if the booking is found */

    printf("Enter booking ID to cancel: ");
    id = readnumber(1, 100000);

    for (i = 0; i < bookcount; i++) {
        if (book[i].id == id) {

            /* move every later booking one place to the left */
            for (j = i; j < bookcount - 1; j++) {
                book[j] = book[j + 1];
            }
            bookcount = bookcount - 1;
            saveBookings();
            printf("Booking %d has been cancelled.\n", id);
            found = 1;
            break;                    /* IDs are unique, so stop searching */
        }
    }

    if (found == 0) {
        printf("No booking found with ID %d.\n", id);
    }
}


/*============================================================================
   BUDGET FILTER, REVENUE REPORT AND ADMIN LOGIN
  ============================================================================ */

/*
  budgetFilter
  Asks for a maximum hotel price per night and lists every city whose hotel
  price is within that limit.
 */
void budgetFilter() {
    int i;
    int found = 0;                    /* becomes 1 if at least one city fits */
    float limit;

    printf("Enter your maximum Budget per night:");
    scanf("%f", &limit);

    printf("\nCities under your budget:\n");
    printf("============================================\n");
    printf("ID    CITY            HOTEL");
    for (i = 0; i < destcount; i++) {
        if (dest[i].hotel <= limit) {
            printf("\n%-4d %-14s  RS. %.0f per night", dest[i].id, dest[i].name, dest[i].hotel);
            found = 1;
        }
    }
    if (found == 0) {
        printf("No city found with in your budget\n");
    }

}

/*
  revenueReport   (admin only)
  Prints a summary of all bookings: how many of each type, the revenue of each
  type, the total and average revenue, and the biggest booking.
 */
void revenueReport() {
    int i;
    int packagecount = 0, customcount = 0;    /* number of bookings of each type */
    int maxindex = 0;                         /* position of the biggest booking */
    float packagetotal = 0, customtotal = 0, total = 0;

    if (bookcount == 0) {
        printf("\nNo bookings yet, so there is no revenue.\n");
        return;
    }

    /* Go through every booking once and add up the figures. */
    for (i = 0; i < bookcount; i++) {
        total = total + book[i].total;

        if (book[i].packageID == 0) {
            customcount++;
            customtotal += book[i].total;
        }

        else {
            packagecount++;
            packagetotal += book[i].total;
        }

        /* Remember the booking with the highest total so far. */
        if (book[i].total > book[maxindex].total) {
            maxindex = i;
        }
    }

    printf("\n=============== REVENUE REPORT ===============\n");
    printf("Total bookings        : %d\n", bookcount);
    printf("Ready-made packages   : %d  (Rs. %.0f)\n", packagecount, packagetotal);
    printf("Custom packages       : %d  (Rs. %.0f)\n", customcount, customtotal);
    printf("----------------------------------------------\n");
    printf("Total revenue         : Rs. %.0f\n", total);
    printf("Average per booking   : Rs. %.0f\n", total / bookcount);
    printf("Biggest booking       : %s (Rs. %.0f)\n",
           book[maxindex].name, book[maxindex].total);
    printf("==============================================\n");

}

/*
 * adminLogin
 * Asks for the admin password. The user has 3 attempts.
 *
 *   returns : 1 if the password is correct, 0 after 3 wrong attempts
 */
int adminLogin() {
    char password[30];
    int attempts;

    for (attempts = 1; attempts <= 3; attempts++) {
        printf("Enter Admin Password: ");
        scanf("%29s", password);

        if (strcmp(password, ADMIN_PASSWORD) == 0) {
            return 1;                 /* correct password */
        }
        else {
            printf("Wrong password!\nAttempts left: %d\n", 3-attempts);
        }
    }
    return 0;                         /* all 3 attempts failed */
}


/*============================================================================
   MAIN MENU
  ============================================================================ */

/*
  main
  Shows the menu again and again until the user chooses 0 (Exit). Options 7, 8
  and 9 are for the admin only, so the password is checked first.
 */
int main() {
    int choice;
    loadBookings();

    do {
        printf("\n==========================================\n");
        printf("   PAKISTAN TOURISM MANAGEMENT SYSTEM\n");
        printf("==========================================\n");
        printf("1. View Destinations\n");
        printf("2. View Ready-Made Packages\n");
        printf("3. Book a Ready-Made Package\n");
        printf("4. Create a Custom Package\n");
        printf("5. Hotel Budget Filter\n");
        printf("6. Search Booking by ID or phone number\n");
        printf("7. View All Bookings (Admin)\n");
        printf("8. Cancel Booking (Admin)\n");
        printf("9. View Revenue Report (Admin)\n");
        printf("0. Exit\n");
        printf("Enter your choice: ");

        choice = readnumber(0, 9);    /* only 0 to 9 can be entered */

        switch (choice) {
            case 1:
                showdestinations();
                break;
            case 2:
                showPackages();
                break;
            case 3:
                bookPackage();
                break;
            case 4:
                customPackage();
                break;
            case 5:
                budgetFilter();
                break;
            case 6:
                searchBooking();
                break;
            case 7:                   /* admin only */
                if (adminLogin() == 1) {
                    viewBookings();
                } else {
                    printf("ACCESS DENIED!\n");
                }
                break;
            case 8:                   /* admin only */
                if (adminLogin() == 1) {
                    cancelBooking();
                } else {
                    printf("ACCESS DENIED!\n");
                }
                break;
            case 9:                   /* admin only */
                if (adminLogin() == 1) {
                    revenueReport();
                } else {
                    printf("ACCESS DENIED!\n");
                }
                break;
            case 0:
                printf("\nThank you for using the system. Goodbye!\n");
                break;
        }
    } while (choice != 0);

    return 0;
}