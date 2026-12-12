#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <limits>
#include <algorithm>
#include <ctime>
using namespace std;
//////////////// GLOBAL VARIABLES //////////////////
//book is overdue after 30 days
const int LOAN_PERIOD_DAYS = 30;
//////////////// STRUCTS //////////////////
//struct inside the vectors "borrowed by" in Book and Media structs
struct BorrowedDate
{
    int borrowed_id;   //ID of who borrowed the book
    string rentdate;   //when the book was borrowed (YYYY-MM-DD)
};
struct Book {
    string b_title;
    string b_author;
    string isbn;
    string b_genre;
    int system_id;                     //internal ID for books
    string b_pubDate;
    int b_totalCopies;                 //total amount of copies
    int b_availableCopies;             //currently available amount of copies
    vector<BorrowedDate> b_borrowedBy; //see above struct ("BorrowedDate")
};
struct Media {
    string m_title;
    string type;                       //CD or DVD
    string m_genre;
    string creator;                    // musician(s)/directors(s)
    int system_idM;                    //internal ID for books
    string m_pubDate;
    int m_totalCopies;                 //total amount of copies
    int m_availableCopies;             //currently available amount of copies
    vector<BorrowedDate> m_borrowedBy; //see above struct ("BorrowedDate")
};
struct Borrower {
    string name;
    int borrower_id;         //ID of the borrower (like a library card)
    string signIn_date;      //date when borrower made the "account"
    int currently_borrowed;  //amount of items the borrower is borrowing
    double fine;             //overdue book fines
};
//////////////// FORWARD DECLARATIONS //////////////////
string DateTime(time_t time, const char* format);
int daysSinceRent(const string& rentdate);
double calculateFine(int borrower, string& rentdate);
//////////////// VECTORS /////////////////
vector<Book> books;
vector<Media> medias;
vector<Borrower> borrowers;
//////////////// FILE HANDLING //////////////////
//// BOOKS ////
void saveBooks() {
    ofstream file("books.csv");
    //writes header
    file << "title;author;isbn;genre;system ID;publication date;total copies;available copies;borrowed by\n";
    for (auto& b : books)
    {
        //'building' the "borrowed by" collumn
        string tmp = "0"; //if "borrowed by" collum in book csv is empty (like when adding a new book), it puts a 0 in that spot
        if (!b.b_borrowedBy.empty() && b.b_borrowedBy[0].borrowed_id >= 0)
            tmp = ""; //if there is already a borrower id, it doesn't add a 0 (it was adding 0s every time it saved the csv)
        for (int i = 0; i < b.b_borrowedBy.size();i++)
        {
         //"borrowed by" collumn fromat: borrowerID$date|borrowerID$date|etc.
            if(i == 0)
            {
                //first entry without a deliminator
                tmp += to_string(b.b_borrowedBy[i].borrowed_id) + "$" + b.b_borrowedBy[i].rentdate;
            }
            else
            {
                //adds a | deliminator between the borrower IDs when there are multiple people borrowing the same book
                tmp += "|" + to_string(b.b_borrowedBy[i].borrowed_id) + "$" + b.b_borrowedBy[i].rentdate;
            }
        }
        //writes CSV contents
        file << b.b_title << ";"
        << b.b_author << ";"
        << b.isbn << ";"
        << b.b_genre << ";"
        << b.system_id << ";"
        << b.b_pubDate << ";"
        << b.b_totalCopies << ";"
        << b.b_availableCopies << ";"
        << tmp //"borrowed by" collumn
        << "\n";
    }
}
void loadBooks() {
    ifstream file("books.csv");
    if (!file.is_open())
    {
        cout << "Unable to access book csv.\n";
    }
    string line;
    //reads every row one at a time
    while (getline(file, line))
    {
        if (line.empty()) continue;
        //checks deliminator, prefers semicolon (german/european) but can detect comma (more common)
        char delim = (line.find(';') != string::npos) ? ';' : ',';
        //splits row into sections
        vector<string> cols;
        size_t start = 0, pos;
        while ((pos = line.find(delim, start)) != string::npos)
        {
            cols.push_back(line.substr(start, pos - start));
            start = pos + 1;
        }
        cols.push_back(line.substr(start));
        //expects min. 9 collumns, skips row if there isn't
        if (cols.size() < 9) continue;
        Book b;
        try {
            //tests if 4th collumn is a number (where the system id should be), if it isn't then the row is the header or messed up and will be skipped
            for (char ch : cols[4])
                if (!isspace((unsigned char)ch) && !isdigit((unsigned char)ch) && ch != '-')
                    throw invalid_argument("not a number");
            b.system_id = stoi(cols[4]);
            b.b_title = cols[0];
            b.b_author = cols[1];
            b.isbn = cols[2];
            b.b_genre = cols[3];
            b.b_pubDate = cols[5];
            b.b_totalCopies = stoi(cols[6]);
            b.b_availableCopies = stoi(cols[7]);
            //reads collumn 8 ("borrowed by") and splits it twice
            vector<BorrowedDate> tempBorr;
            if (!cols[8].empty())
            {
                stringstream strstrea (cols[8]);
                stringstream str2;
                string t;
                string t2;
                BorrowedDate bd;
                char del='|';    //deliminator between borrowers
                char del2 = '$'; //deliminator between ID number and date of that borrower
                //split borrowers
                while(getline(strstrea,t,del))
                {
                    int counter = 0;
                    stringstream str2(t);
                    //then split ID and date
                    while (getline(str2, t2, del2))
                    {
                        counter++;
                        if(!t2.empty())
                        {
                            if(counter == 1)
                                bd.borrowed_id = stoi(t2); //ID
                            else
                            {
                                bd.rentdate = t2; //date
                                tempBorr.push_back(bd);
                            }
                        }
                    }
                }
            }
            b.b_borrowedBy = tempBorr;
        }
        catch (...)
        {
          continue; //skip header or messed up row
        }
        books.push_back(b);
    }
}
//// MEDIA (CD/DVD) ////
void saveMedia() {
    ofstream file("media.csv");
    //writes header
    file << "title;type;genre;creator;system ID;publication date;total copies;available copies;borrowed by\n";
    for (auto& m : medias)
    {
        //'building' the "borrowed by" collumn
        string tmp = "0"; //if "borrowed by" collum in book csv is empty (like when adding new media), it puts a 0 in that spot
        if (!m.m_borrowedBy.empty() && m.m_borrowedBy[0].borrowed_id >= 0)
            tmp = "";//if there is already a borrower id, it doesn't add a 0 (it was adding 0s every time it saved the csv)
        for (int i = 0; i < m.m_borrowedBy.size(); i++)
        {
          //"borrowed by" collumn fromat: borrowerID$date|borrowerID$date|etc.
            if (i == 0)
            {
                //first entry without a deliminator
                tmp += to_string(m.m_borrowedBy[i].borrowed_id) + "$" + m.m_borrowedBy[i].rentdate;
            }
            else
            {
                //adds a | deliminator between the borrower IDs when there are multiple people borrowing the same book
                tmp += "|" + to_string(m.m_borrowedBy[i].borrowed_id) + "$" + m.m_borrowedBy[i].rentdate;
            }
        }
        //writes CSV contents
        file << m.m_title << ";"
            << m.type << ";"
            << m.m_genre << ";"
            << m.creator << ";"
            << m.system_idM << ";"
            << m.m_pubDate << ";"
            << m.m_totalCopies << ";"
            << m.m_availableCopies << ";"
            << tmp //"borrowed by" collumn
            << "\n";
    }
}
void loadMedia() {
    ifstream file("media.csv");
    if (!file.is_open()) {
        cout << "Unable to access media csv.\n";
    }
    string line;
    //reads every row one at a time
    while (getline(file, line)) {
        if (line.empty()) continue;
        //checks deliminator, prefers semicolon (german/european) but can detect comma (more common)
        char delim = (line.find(';') != string::npos) ? ';' : ',';
        //splits row into sections
        vector<string> cols;
        size_t start = 0, pos;
        while ((pos = line.find(delim, start)) != string::npos) {
            cols.push_back(line.substr(start, pos - start));
            start = pos + 1;
        }
        cols.push_back(line.substr(start));
        //expects min. 9 collumns, skips row if there isn't
        if (cols.size() < 9) continue;
        Media m;
        try {
            //tests if 4th collumn is a number (where the system id should be), if it isn't then the row is the header or messed up and will be skipped
            for (char ch : cols[4])
                if (!isspace((unsigned char)ch) && !isdigit((unsigned char)ch) && ch != '-')
                    throw invalid_argument("not a number");
            m.system_idM = stoi(cols[4]);
            m.m_title = cols[0];
            m.type = cols[1];
            m.m_genre = cols[2];
            m.creator = cols[3];
            m.m_pubDate = cols[5];
            m.m_totalCopies = stoi(cols[6]);
            m.m_availableCopies = stoi(cols[7]);
            //reads collumn 8 ("borrowed by") and splits it twice
            vector<BorrowedDate> tempBorr;
            if (cols.size() > 8 && !cols[8].empty())
            {
                stringstream strstrea(cols[8]);
                string t;
                string t2;
                BorrowedDate bd;
                char del = '|';    //deliminator between borrowers
                char del2 = '$';   //deliminator between ID number and date of that borrower
                //split borrowers
                while (getline(strstrea, t, del))
                {
                    int counter = 0;
                    stringstream str2(t);
                    //then split ID and date
                    while (getline(str2, t2, del2))
                    {
                        counter++;
                        if (!t2.empty())
                        {
                            if (counter == 1)
                                bd.borrowed_id = stoi(t2); //ID
                            else
                            {
                                bd.rentdate = t2; //date
                                tempBorr.push_back(bd);
                            }
                        }
                    }
                }
            }
            m.m_borrowedBy = tempBorr;
        }
        catch (...) {
            continue; //skip header or messed up row
        }
        medias.push_back(m);
    }
}
//// BORROWERS ////
void saveBorrowers() {
    ofstream file("borrowers.csv");
    //writes header
    file << "name;borrower ID;sign in date;currently borrowed\n";
    //writes CSV contents
    for (auto& bo : borrowers)
        file << bo.name << ";"
        << bo.borrower_id << ";"
        << bo.signIn_date << ";"
        << bo.currently_borrowed
        << "\n";
}
void loadBorrowers() {
    ifstream file("borrowers.csv");
    if (!file.is_open()) {
        cout << "Unable to access borrower csv.\n";
    }
    string line;
    //reads every row one at a time
    while (getline(file, line)) {
        if (line.empty()) continue;
        //checks deliminator, prefers semicolon (german/european) but can detect comma (more common)
        char delim = (line.find(';') != string::npos) ? ';' : ',';
        vector<string> cols;
        size_t start = 0, pos;
        while ((pos = line.find(delim, start)) != string::npos) {
            cols.push_back(line.substr(start, pos - start));
            start = pos + 1;
        }
        cols.push_back(line.substr(start));
        //expects min. 4 collumns
        if(cols.size() < 4) continue;
        Borrower bo;
        try {
            bo.name = cols[0];
            bo.borrower_id = stoi(cols[1]);
            bo.signIn_date = cols[2];
            bo.currently_borrowed = stoi(cols[3]);
        }
        catch (...) {
            continue; //skip header or messed up row
        }
        borrowers.push_back(bo);
    }
}
////////////////////////////////////////////////////////////////////////////
/////////////1/////////////
/////// BORROW / RETURN BOOKS ////////
void borrow_returnBook() {
    int borrow_return_book_choice; //varible for switch menu
    int id = 0; //stores user input for id of book being borrowed/returned
    bool bookfound = false; //for checking if borrower id exists for borrowing
    bool wrongid = true; //for checking if borrower id exists for returning
    for (;;)
    {
        cout << '\n' << "***************" << '\n'
            << "1. borrow book" << '\n'
            << "2. return book" << '\n'
            << "3. exit" << '\n'
            << "***************" << '\n';
        cout << "Enter number:" << '\n';
        cin >> borrow_return_book_choice;
        switch (borrow_return_book_choice) {
 ////BORROW////
        case 1:
            cout << '\n' << "Enter book ID of book being borrowed: ";
            cin >> id;
                if (!cin) // user didn't input a number
                {
                     cin.clear();
                     cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                }
            for (auto& b : books)
            {
                if (b.system_id == id) //compare user input to IDs in book csv to see if the book exists
                {
                    //check if book has copies available to borrow
                    if (b.b_availableCopies <= 0)
                    {
                        cout << "\n" << "Book is currently not available." << "\n";
                        break;
                    }
                    BorrowedDate borrowerId;
                    cout << "Borrower ID: ";
                    cin >> borrowerId.borrowed_id;
                         if (!cin) // user didn't input a number
                         {
                             cin.clear();
                             cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                         }
                    //compare user input to IDs in borrower csv to see if the borrower exists
                    bool exists = false;
                    for (int e = 0; e < borrowers.size(); e++)
                    {
                         if (borrowers[e].borrower_id == borrowerId.borrowed_id)
                          {
                            exists = true;
                            borrowers[e].currently_borrowed++;
                           break;
                         }
                    }
                   for (auto& bo : borrowers) //increase "currently borrowed" amount by 1
                        {
                            if (bo.borrower_id == borrowerId.borrowed_id) {
                                bo.currently_borrowed++;
                                break;
                            }
                         break;
                        }
                    if (!exists) //input doesn't match existing ID
                    {
                        cout << "\n" << "No borrower found with that ID." << "\n";
                        break;
                    }
                    //reduce avaiable copies by 1
                    b.b_availableCopies--;
                    time_t now; //ctime data type
                    time(&now);
                    borrowerId.rentdate = DateTime(now, "%Y-%m-%d"); //adds date in "borrowed by" column
                    //set current date as date when book was borrowed ("rentdate"), see below
                    //add borrower ID in "borrowed by" collumn
                    b.b_borrowedBy.push_back(borrowerId);
                    cout << "\n" << "Borrowed successfully." << "\n";
                    saveBooks();
                    saveBorrowers();
                    break;
                }
                cout << '\n' << "Book not found." << '\n';
                break;
            }
         continue;
 ////RETURN////
        case 2:
            cout << '\n' << "Enter book ID of book being retuned: ";
            cin >> id;
            if (!cin) //user didn't input a number failsafe
            {
                cin.clear();
                cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            for (auto& b : books)
            {
                if (b.system_id == id) //compare user input to IDs in book csv to see if the book exists
                {
                    cout << '\n' << "Borrowed by: " << '\n';
                    for (int i = 0; i < b.b_borrowedBy.size();i++) //shows all borrowers (IDs) that are borrwing that book and if they have fines
                    {
                        cout << b.b_borrowedBy[i].borrowed_id << " | "
                             << calculateFine(b.b_borrowedBy[i].borrowed_id, b.b_borrowedBy[i].rentdate) << " Euro" << '\n'; //€ sign can't be properly printed
                    }
                    bookfound = true;
                }
            }
              if (!bookfound)
              {
                  cout << '\n' << "Book not found." << '\n';
                  continue;
              }
            int borrowerID_2;
            cout << '\n' << "Enter borrower ID of the borrower returning the book:";
            cin >> borrowerID_2;
            if (!cin) // user didn't input a number
            {
                cin.clear();
                cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            //delete only that borrowers ID and borrow-date
            for (auto& b : books)
            {
                if (b.system_id == id)
                {
                    for (auto it = b.b_borrowedBy.begin(); it != b.b_borrowedBy.end(); ++it)
                    {
                        if (it->borrowed_id == borrowerID_2)
                        {
                            b.b_borrowedBy.erase(it);
                            wrongid = false;
                            break;
                        }
                    }
                }
            }
            if (wrongid)
            {
                cout << '\n' << "This borrower isn't borrowing this book." << '\n';
                continue;
            }
            //reduce "currently borrowed" by 1 in borrowers csv
            for (auto& bo : borrowers)
            {
                if (bo.borrower_id == borrowerID_2 && bo.currently_borrowed > 0) {
                    bo.currently_borrowed--;
                    break;
                }
            }
            //get rid of fine for that book
            //increase avaiable copies by 1
            for (auto& b : books)
            {
                if (b.system_id == id)
                {
                    b.b_availableCopies++;
                    cout << '\n' << "Returned." << '\n';
                    break;
                }
            }
            saveBooks();
            saveBorrowers();
         continue;
////exit////
        case 3:
            cout << '\n' << "Returning to main menu." << '\n';
            cin.clear();
            cin.ignore();
            break;
        default:
            cout << '\n' << "Please only enter numbers [1-3]" << '\n';
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
      break;
    }
}
//converts time_t (timestamp) into string
string DateTime(time_t time, const char* format)
{
    char buffer[90];
    struct tm* timeinfo = localtime(&time);
    strftime(buffer, sizeof(buffer), format, timeinfo);
    return buffer;
}
//calculates days since item was borrowed
int daysSinceRent(const string& rentdate)
{
    //parses date (YYYY-MM-DD)
    if (rentdate.size() < 10) return -1;
    struct tm rentTime = {};
    try {
        rentTime.tm_year = stoi(rentdate.substr(0, 4)) - 1900; //years since 1900
        rentTime.tm_mon  = stoi(rentdate.substr(5, 2)) - 1;    //month (0-jan, 11-dec)
        rentTime.tm_mday = stoi(rentdate.substr(8, 2));        //day
    }
    catch (...) {
        return -1; //in case of incorrect date format
    }
    //converts borrow-date to time_t
    time_t rentEpoch = mktime(&rentTime);
    if (rentEpoch == -1) return -1;
    time_t now; //gets current date
    time(&now);
    double diff = difftime(now, rentEpoch); //calculates how much time has passed between now and the borrow-date
    return (int)(diff / (60 * 60 * 24)); //converts seconds to days
}
//calculates fines on the spot when needed
double calculateFine(int borrower, string& rentdate)
{
    double fine = 0;
    //days since rent, fine for first day 2 euro, then + 0.5 per day, hard cap at 10 euro
    int days = daysSinceRent(rentdate);
    int overdue = days - LOAN_PERIOD_DAYS;
    if (overdue > 0)
    {
        fine += 2;
        overdue -= 1;
        fine += overdue * 0.5;
        if (fine > 10)
        {
            fine = 10.0;
        }
    }
    return fine;
}
/////////////2/////////////
/////// SEARCH BOOKS ////////
void searchBook() {
    int search_book_choice;
    string key;
    for (;;) {
        cout << '\n' << "*** Search Books ***" << '\n'
            << "Search by:" << '\n'
            << "1. title" << '\n'
            << "2. author" << '\n'
            << "3. genre" << '\n'
            << "4. exit" << '\n'
            << "********************" << '\n';
        cout << "Enter number:" << endl;
        cin >> search_book_choice;
        switch (search_book_choice)
        {
////search by title////
        case 1:
            cin.ignore();
            cout << '\n' << "Search by title: " << '\n';
            getline(cin, key); //read whole input
            cout << endl; //for nicer lloking output
            //shows all book that include the input
            for (auto& b : books)
            {
                //converts input and titles to lowercase for search, makes search case insensitive
                string tolowertitle = b.b_title;
                string tolowerinput = key;
                //converts user input to lowercase
                for (auto& x : tolowerinput)
                    x = tolower(x);
                //converts titles to lowercase
                for(auto& x : tolowertitle)
                    x = tolower(x);
                if (tolowertitle.find(tolowerinput) != string::npos)
                {
                    cout << b.b_title << " | "
                    << b.b_author << " | "
                    << b.b_genre << " | "
                    << "copies available: " << b.b_availableCopies
                    << "\n";
                }
            }
            cout << '\n' << "Search complete." << '\n';
            continue;
            //if there are no books it will only show "Search complete"
////search by author////
        case 2:
            cin.ignore();
            cout << '\n' << "Search by author: " << '\n';
            getline(cin, key);
            cout << endl;
            for (auto& b : books)
            {
                //make search case insensitive
                string tolowerauthor = b.b_author;
                string tolowerinput = key;
                //converts user input to lowercase
                for (auto& x : tolowerinput)
                    x = tolower(x);
                //converts authorss to lowercase
                for (auto& x : tolowerauthor)
                    x = tolower(x);
                if (tolowerauthor.find(tolowerinput) != string::npos)
                {
                    cout << b.b_title << " | "
                    << b.b_author << " | "
                    << b.b_genre << " | "
                    << "copies available: " << b.b_availableCopies
                    << "\n";
                }
            }
            cout << '\n' << "Search complete." << '\n';
            continue;
////search by genre////
        case 3:
            cin.ignore();
            cout << '\n' << "Search by genre: " << '\n';
            getline(cin, key);
            cout << endl;
            for (auto& b : books)
            {
                //makes search case insensitive
                string tolowergenre = b.b_genre;
                string tolowerinput = key;
                //converts user input to lowercase
                for (auto& x : tolowerinput)
                    x = tolower(x);
                //converts genres to lowercase
                for (auto& x : tolowergenre)
                    x = tolower(x);
                if (tolowergenre.find(tolowerinput) != string::npos)
                {
                    cout << b.b_title << " | "
                    << b.b_author << " | "
                    << b.b_genre << " | "
                    << "copies available: " << b.b_availableCopies
                    << "\n";
                }
            }
            cout << '\n' << "Search complete." << '\n';
            continue;
////exit////
        case 4:
            cout << '\n' << "Returning to main menu." << '\n';
            cin.clear();
            cin.ignore();
            break;
        default:
            cout << '\n' << "Please only enter numbers [1-4]" << '\n';
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
      break;
    }
}
/////////////3/////////////
/////// ADD / REMOVE BOOKS ////////
void add_removeBook() {
int add_remove_book_choice;
Book b;
int copies = 0;
bool keepgoing = true;
string answ;
string answ2;
vector<int> v = vector<int>();
int id;
bool exists = false;
for (;;)
{
    cout << '\n' << "***************" << '\n'
        << "1. add book" << '\n'
        << "2. remove book" << '\n'
        << "3. exit" << '\n'
        << "***************" << '\n';
    cout << "Enter number:" << endl;
    cin >> add_remove_book_choice;
    switch (add_remove_book_choice) {
////ADD////
    case 1:
        cout << '\n' << "ISBN: " << '\n';
        cin >> b.isbn;
          if (!cin)
          {
              cin.clear();
              cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
          }
        //check if isbn is in the system already
        for (auto& bk : books)
        {
            if (bk.isbn == b.isbn) //if isbn exists, add copies to total and available amount
            {
                cout << '\n' << "Book already exists. How many copies should be added?" << '\n';
                cin >> copies;
                  if (!cin) // user didn't input a number
                  {
                      cin.clear();
                      cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                  }
                bk.b_availableCopies += copies;
                bk.b_totalCopies += copies;
                saveBooks();
                break;
            }
        }
        //isbn is not in the system already
        while (keepgoing)
        {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Title: "; getline(cin, b.b_title);
            cout << "Author(s): "; getline(cin, b.b_author);
            cout << "Genre(s): "; getline(cin, b.b_genre);
            cout << "Publication date: "; getline(cin, b.b_pubDate);
            cout << "Copies: ";
            cin >> b.b_totalCopies;
              if (!cin) // user didn't input a number
              {
                  cin.clear();
                  cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
              }
            b.b_availableCopies = b.b_totalCopies;
            //show user all inputs again for verification
            cout << '\n' << "Title: " << b.b_title;
            cout << '\n' << "Author(s): " << b.b_author;
            cout << '\n' << "ISBN: " << b.isbn;
            cout << '\n' << "Genre(s): " << b.b_genre;
            cout << '\n' << "Publication date: " << b.b_pubDate;
            cout << '\n' << "Copies: " << b.b_totalCopies << '\n';
            cout << '\n' << "Everything correct? Y/N" << '\n';
            cout << "Note: please use '/' (forward slash) when adding multiple authors or genres. Please do not use a comma or semicolon." << '\n';
            cin >> answ;
            if (answ == "Y" || answ == "y")
            {
             keepgoing = false; //leave loop when answer is yes
            }
            else
            {
              cout << '\n' << "Exit? Y/N" << '\n';
              cin >> answ2;
              if (answ2 == "Y" || answ2 == "y")
              {
                keepgoing = false;
                return;
              }
            }
           //when answer is not yes (any input that isn't y), user is prompted to input everything again, unless they choose to exit
        }
        //automatically gives new book a system ID
        //sorts system IDs by size to find largest number
        for (int i = 0;i < books.size();i++) //goes through all entries
        {
            if (v.empty())
                v.push_back(books[i].system_id);
            else
            {
                if (v.back() < books[i].system_id) //if the ID that is read is larger than the ID that is currently last
                    v.push_back(books[i].system_id); //then that more recent gets put last
            }
        }
        b.system_id = v.back() + 1; //the new system ID will be that last ID + 1
        //new book added, save csv
        books.push_back(b);
        saveBooks();
        cout << '\n' << "Book added!" << '\n';
      continue;
////REMOVE////
    case 2:
        cout << '\n' << "Note: be very sure the ID is for the book you want to remove." << '\n';
        cout << "Enter book ID of book being removed: " << '\n';
        cin >> id;
        if (!cin)
        {
            cin.clear();
            cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        for (size_t i = 0; i < books.size(); ++i)
        {
            if (books[i].system_id == id)
            {
                  exists = true;
                  books.erase(books.begin() + i); //book removed from vector
                  cout << '\n' << "Removed!" << '\n';
                  saveBooks();
                  break;
            }
        }
        if (!exists)
            cout << '\n' << "Book not found." << '\n';
        continue;
////exit////
    case 3:
        cout << '\n' << "Returning to main menu." << '\n';
        cin.clear();
        cin.ignore();
        break;
    default:
        cout << '\n' << "Please only enter numbers [1-3]" << '\n';
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        continue;
    }
   break;
}
}
/////////////4/////////////
/////// OVERDUE BOOKS ////////
void overdueBook() {
    cout << '\n' << "Overdue books (loan period: " << LOAN_PERIOD_DAYS << " days): " << '\n';
    bool found = false;
    //checks all borrowed by vectors for borrow-date
    for (auto& b : books)
    {
        for (auto& bd : b.b_borrowedBy)
        {
            int days = daysSinceRent(bd.rentdate);
            if (days > LOAN_PERIOD_DAYS)
            {
                //gets borrower name and their fines
                string borrowerName = "Unknown";
                for (auto& bo : borrowers) {
                    if (bo.borrower_id == bd.borrowed_id) {
                        borrowerName = bo.name;
                        break;
                    }
                }
                //shows books that are overdue and their borrowers
                cout << b.b_title
                     << " (ID: " << b.system_id << ")"
                     << " | Borrower: " << borrowerName
                     << " (ID: " << bd.borrowed_id << ")"
                     << " | Borrowed: " << bd.rentdate
                     << " | " << days << " days ago"
                     << " | " << (days - LOAN_PERIOD_DAYS) << " days overdue"
                     << " | Fines: " << calculateFine(bd.borrowed_id, bd.rentdate) << '\n';
                found = true;
            }
        }
    }
    if (!found)
        cout << "No overdue books." << '\n';
}
/////////////5/////////////
/////// BORROW / RETURN CD/DVD ////////
void borrow_returnMedia() {
int borrow_return_media_choice;
int id = 0;
bool mediaFound = false;
bool wrongId = true;
    for (;;)
    {
        cout << '\n' << "***************" << '\n'
            << "1. borrow CD/DVD" << '\n'
            << "2. return CD/DVD" << '\n'
            << "3. exit" << '\n'
            << "***************" << '\n';
        cout << "Enter number:" << endl;
        cin >> borrow_return_media_choice;
        switch (borrow_return_media_choice)
        {
////BORROW////
        case 1:
            cout << '\n' << "Enter media ID of CD/DVD being borrowed: ";
            cin >> id;
            if (!cin) // user didn't input a number
            {
                cin.clear();
                cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            for (auto& m : medias)
            {
                if (m.system_idM == id) //compare user input to IDs in media csv to see if media exists
                {
                    //check if media has copies available to borrow
                    if (m.m_availableCopies <= 0)
                    {
                        cout << '\n' << "Media is currently not available." << '\n';
                        break;
                    }
                    BorrowedDate borrowerId;
                    cout << "Borrower ID: ";
                    cin >> borrowerId.borrowed_id;
                    if (!cin) //user didn't input a number
                    {
                        cin.clear();
                        cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    }
                    //compare user input to IDs in borrower csv to see if borrower exists
                    bool exists = false;
                    for (int e = 0; e < borrowers.size(); e++)
                    {
                        if (borrowers[e].borrower_id == borrowerId.borrowed_id) {
                            exists = true;
                            borrowers[e].currently_borrowed++;
                            break;
                        }
                    }
                    for (auto& bo : borrowers) //increase "currently borrowed" amount by 1
                    {
                        if (bo.borrower_id == borrowerId.borrowed_id) {
                            bo.currently_borrowed++;
                            break;
                        }
                      break;
                    }
                    if (!exists) //input doesn't match ID
                    {
                        cout << '\n' << "No borrower found with that ID." << '\n';
                        break;
                    }
                    //reduce available copies by 1
                    m.m_availableCopies--;
                    time_t now;
                    time(&now);
                    borrowerId.rentdate = DateTime(now, "%Y-%m-%d");
                    //add borrower ID in "borrowed by" collumn
                    m.m_borrowedBy.push_back(borrowerId);
                    cout << '\n' << "Borrowed successfully." << '\n';
                    saveMedia();
                    saveBorrowers();
                    break;
                }
             cout << '\n' << "Media not found." << '\n';
             break;
            }
          continue;
////RETURN////
        case 2:
            cout << '\n' << "Enter media ID of CD/DVD being returned: ";
            cin >> id;
            if (!cin) // user didn't input a number
            {
                cin.clear();
                cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            for (auto& m : medias)
            {
                if (m.system_idM == id) //compare user input to IDs in media csv to see if media exists
                {
                   cout << '\n' << "Borrowed by: " << '\n';
                    for (int i = 0; i < m.m_borrowedBy.size(); i++) //shows all borrowers (IDs) that are borrowing that media
                    {
                        cout << m.m_borrowedBy[i].borrowed_id << " | "
                        << calculateFine(m.m_borrowedBy[i].borrowed_id, m.m_borrowedBy[i].rentdate) << " Euro" << '\n';
                    }
                    mediaFound = true;
                }
            }
            if (!mediaFound)
            {
                cout << "Media not found.\n";
                continue;
            }
            int borrowerID_2;
            cout << "Enter borrower ID: ";
            cin >> borrowerID_2;
            if (!cin) // user didn't input a number
            {
                cin.clear();
                cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            //delete only that borrowers ID and borrower-date
            for (auto& m : medias)
            {
                if (m.system_idM == id)
                {
                    for (auto it = m.m_borrowedBy.begin(); it != m.m_borrowedBy.end(); ++it)
                    {
                        if (it->borrowed_id == borrowerID_2)
                        {
                            m.m_borrowedBy.erase(it);
                            wrongId = false;
                            //reduce "currently borrowed" by 1 in borrowers csv
                            for (auto& bo : borrowers)
                            {
                                if (bo.borrower_id == borrowerID_2 && bo.currently_borrowed > 0)
                                {
                                    bo.currently_borrowed--;
                                    break;
                                }
                            }
                            break;
                        }
                    }
                }
            }
            if (wrongId)
            {
                cout << '\n' << "This borrower isn't borrowing this item." << '\n';
                continue;
            }
            //increase available copies by 1
            for (auto& m : medias)
            {
                if (m.system_idM == id)
                {
                    m.m_availableCopies++;
                    cout << '\n' << "Returned." << '\n';
                    break;
                }
            }
            saveBooks();
            saveBorrowers();
         continue;
////exit////
        case 3:
            cout << '\n' << "Returning to main menu." << '\n';
            cin.clear();
            cin.ignore();
            break;
        default:
            cout << '\n' << "Please only enter numbers [1-3]" << '\n';
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
        break;
    }
}
/////////////6/////////////
/////// SEARCH CD/DVD ////////
void searchMedia() {
    int search_media_choice;
    string mkey;
    for (;;)
    {
        cout << '\n' << "***************" << '\n'
            << "Search by:" << '\n'
            << "1. title" << '\n'
            << "2. creator" << '\n'
            << "3. genre" << '\n'
            << "4. exit" << '\n'
            << "***************" << '\n';
        cout << "Enter number:" << endl;
        cin >> search_media_choice;
        switch (search_media_choice)
        {
////search by title////
        case 1:
            cin.ignore();
            cout << '\n' << "Search by title: " << '\n';
            getline(cin, mkey);
            cout << endl;
            //show all media that includes the input characters
            for (auto& m : medias)
            {
                //make search case insensitive
                string tolowertitle = m.m_title;
                string tolowerinput = mkey;
                //converts user input to lowercase
                for (auto& x : tolowerinput)
                    x = tolower(x);
                //converts titles to lowercase
                for (auto& x : tolowertitle)
                    x = tolower(x);
                if (tolowertitle.find(tolowerinput) != string::npos)
                {
                    cout << m.type << " | "
                    << m.m_title << " | "
                    << m.creator << " | "
                    << m.m_genre << " | "
                    << "copies available: " << m.m_availableCopies
                    << "\n";
                }
            }
            cout << '\n' << "Search complete." << '\n';
            continue;
            //if there is no media that matches the search it will only show "Search complete"
////search by creator////
        case 2:
            cin.ignore();
            cout << '\n' << "Search by creator: " << '\n';
            getline(cin, mkey);
            cout << endl;
            for (auto& m : medias)
            {
                //make search case insensitive
                string tolowercreator = m.creator;
                string tolowerinput = mkey;
                //converts user input to lowercase
                for (auto& x : tolowerinput)
                    x = tolower(x);
                //converts titles to lowercase
                for (auto& x : tolowercreator)
                    x = tolower(x);
                if (tolowercreator.find(tolowerinput) != string::npos)
                {
                    cout << m.type << " | "
                    << m.m_title << " | "
                    << m.creator << " | "
                    << m.m_genre << " | "
                    << "copies available: " << m.m_availableCopies
                    << "\n";
                }
            }
            cout << '\n' << "Search complete." << '\n';
            continue;
////search by genre////
        case 3:
            cin.ignore();
            cout << '\n' << "Search by genre: " << '\n';
            getline(cin, mkey);
            cout << endl;
            for (auto& m : medias)
            {
                //make search case insensitive
                string tolowergenre = m.m_genre;
                string tolowerinput = mkey;
                //converts user input to lowercase
                for (auto& x : tolowerinput)
                    x = tolower(x);
                //converts titles to lowercase
                for (auto& x : tolowergenre)
                    x = tolower(x);
                if (tolowergenre.find(tolowerinput) != string::npos)
                {
                    cout << m.type << " | "
                    << m.m_title << " | "
                    << m.creator << " | "
                    << m.m_genre << " | "
                    << "copies available: " << m.m_availableCopies
                    << "\n";
                }
            }
            cout << '\n' << "Search complete." << '\n';
            continue;
////exit////
        case 4:
            cout << '\n' << "Returning to main menu." << '\n';
            cin.clear();
            cin.ignore();
            break;
        default:
            cout << '\n' << "Please only enter numbers [1-4]" << '\n';
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
      break;
    }
}
/////////////7/////////////
/////// ADD / REMOVE CD/DVD ////////
void add_removeMedia() {
int add_remove_media_choice;
Media m;
int copies = 0;
bool keepgoing = true;
string answ;
string answ2;
vector<int> v = vector<int>();
int id;
bool exists = false;
    for (;;) {
    cout << '\n' << "***************" << '\n'
        << "1. add CD/DVD" << '\n'
        << "2. remove CD/DVD" << '\n'
        << "3. exit" << '\n'
        << "***************" << '\n';
      cout << "Enter number:" << endl;
      cin >> add_remove_media_choice;
      switch (add_remove_media_choice)
      {
////ADD////
        case 1:
         cout << '\n' << "Title of media: ";
         cin >> m.m_title;
         if (!cin)
         {
             cin.clear();
             cin.ignore(numeric_limits<streamsize>::max(), '\n');
         }
          //check if title already exists
           for (auto& md : medias)
           {
              if (md.m_title == m.m_title) //if title exists, add copies to total and available amount
              {
                 cout << '\n' << "Media already exists. How many copies should be added?" << '\n';
                 cin >> copies;
                   if (!cin) // user didn't input a number
                   {
                       cin.clear();
                       cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                   }
               md.m_availableCopies += copies;
               md.m_totalCopies += copies;
               saveBooks();
               break;
              }
           }
           //title is not in the system already
           while (keepgoing)
           {
              cin.ignore(numeric_limits<streamsize>::max(), '\n');
              cout << "Type(CD/DVD): "; getline(cin, m.type);
              cout << "Creator(s): "; getline(cin, m.creator);
              cout << "Genre: "; getline(cin, m.m_genre);
              cout << "Publication date(s): "; getline(cin, m.m_pubDate);
              cout << "Copies: ";
              cin >> m.m_totalCopies;
                 if (!cin) // user didn't input a number
                 {
                     cin.clear();
                     cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                 }
              m.m_availableCopies = m.m_totalCopies;
              //show user all inputs again for verification
              cout << '\n' << "Title: " << m.m_title;
              cout << '\n' << "Creator(s): " << m.creator;
              cout << '\n' << "Type: " << m.type;
              cout << '\n' << "Genre(s): " << m.m_genre;
              cout << '\n' << "Publication date: " << m.m_pubDate;
              cout << '\n' << "Copies: " << m.m_totalCopies << '\n';
              cout << '\n' << "Everything correct? Y/N" << '\n';
              cout << "Note: please use '/' (forward slash) when adding multiple creators or genres. Please do not use a comma or semicolon." << '\n';
              cin >> answ;
              if (answ == "Y" || answ == "y")
              {
                  keepgoing = false; //leave loop when answer is yes
              }
              else
              {
                  cout << '\n' << "Exit? Y/N" << '\n';
                  cin >> answ2;
                  if (answ2 == "Y" || answ2 == "y")
                  {
                      keepgoing = false;
                      return;
                  }
              }
           }
               //automatically gives new book a system ID
               //sorts system IDs by size to find largest number
               for (int i = 0;i < medias.size();i++) //goes through all entries
               {
                   if (v.empty())
                     v.push_back(medias[i].system_idM);
                else
                {
                   if (v.back() < medias[i].system_idM) //if the ID that is read is larger than the ID that is currently last
                     v.push_back(medias[i].system_idM); //then that more recent gets put last
                }
               }
               m.system_idM = v.back() + 1; //the new system ID will be that last ID + 1
              //new book added, save csv
              medias.push_back(m);
              saveMedia();
              cout << '\n' << "Media added!" << '\n';
            continue;
////REMOVE////
       case 2:
           cout << '\n' << "Note: be very sure the ID is for the media you want to remove." << '\n';
           cout << "Enter media ID of media being removed: " << '\n';
           cin >> id;
           if (!cin)
           {
               cin.clear();
               cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
           }
          for (size_t i = 0; i < medias.size(); ++i)
          {
             if (medias[i].system_idM == id)
             {
                exists = true;
                medias.erase(medias.begin() + i); //media removed from vector
                cout << "Removed media.\n";
                saveMedia();
                break;
             }
          }
          if (!exists)
            cout << '\n' << "Media not found." << '\n';
          continue;
////exit////
       case 3:
           cout << '\n' << "Returning to main menu." << '\n';
           cin.clear();
           cin.ignore();
           break;
       default:
           cout << '\n' << "Please only enter numbers [1-3]" << '\n';
           cin.clear();
           cin.ignore(numeric_limits<streamsize>::max(), '\n');
           continue;
      }
     break;
    }
}
/////////////9/////////////
//////LIST OF BORROWED ITEMS///////
void listAllBorrowed() {
    cout << "\n****** System Status: ******" << endl;
    cout << '\n' << "Total books loaded in memory: " << books.size() << endl;
    cout << "Total media loaded in memory: " << medias.size() << endl;
    // Check just the first book to see if it has ANY data
    if (books.empty()) loadBooks(); // Ensure books are loaded if not already
    if (medias.empty()) loadMedia(); // Ensure media are loaded if not already
    cout << '\n' << "***** All Currently Borrowed Items *****" << endl;
    bool found = false;
    int borrowedCount = 0;
    // Books
    for (auto& b : books) {
        if (!b.b_borrowedBy.empty()) {
            for (auto& bd : b.b_borrowedBy) {
                // Find borrower name
                string bName = "Unknown";
                for (auto& bo : borrowers) {
                    if (bo.borrower_id == bd.borrowed_id) { bName = bo.name; break; }
                }
                cout << "[BOOK]  " << b.b_title << " (ID: " << b.system_id << ")" << endl;
                cout << "Borrower: " << bName << " (ID: " << bd.borrowed_id << ")" << endl;
                cout << "Date: " << bd.rentdate << " (" << daysSinceRent(bd.rentdate) << " days ago)" << endl;
                found = true;
                borrowedCount++;
            }
        }
    }
    // Media: CDs/DVDs
    for (auto& m : medias) {
        if (!m.m_borrowedBy.empty()) {
            for (auto& bd : m.m_borrowedBy) {
                // Find borrower name
                string bName = "Unknown";
                for (auto& bo : borrowers) {
                    if (bo.borrower_id == bd.borrowed_id) { bName = bo.name; break; }
                }
                cout << "[" << m.type << "]  " << m.m_title << " (ID: " << m.system_idM << ")" << endl;
                cout << "Borrower: " << bName << " (ID: " << bd.borrowed_id << ")" << endl;
                cout << "Date: " << bd.rentdate << " (" << daysSinceRent(bd.rentdate) << " days ago)" << endl;
                found = true;
                borrowedCount++;
            }
        }
    }
    // Summary Report
    if (!found) {
        cout << "\nNo active loans (Books or Media) found in the system." << endl;
    }
    else {
        cout << "\nTotal items currently borrowed: " << borrowedCount << endl;
    }
    // Return to menu logic
    cout << "\nPress ENTER to return to Main Menu...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get(); // Wait for user to press Enter
}
/////////////8/////////////
/////// OVERDUE CD/DVD ////////
void overdueMedia() {
    cout << '\n' << "Overdue media (loan period: " << LOAN_PERIOD_DAYS << " days):" << '\n';
    bool found = false;
    //checks all borrowed by vectors for borror-date
    for (auto& m : medias)
    {
        for (auto& bd : m.m_borrowedBy)
        {
            int days = daysSinceRent(bd.rentdate);
            if (days > LOAN_PERIOD_DAYS)
            {
                //get borrower name
                string borrowerName = "Unknown";
                for (auto& bo : borrowers) {
                    if (bo.borrower_id == bd.borrowed_id) {
                        borrowerName = bo.name;
                        break;
                    }
                }
                //shows media that are overdue and their borrowers
                cout << m.type << " | " << m.m_title
                     << " | ID: " << m.system_idM
                     << " | Borrower: " << borrowerName
                     << " (ID: " << bd.borrowed_id << ")"
                     << " | Rented: " << bd.rentdate
                     << " | " << days << " days ago"
                     << " | " << (days - LOAN_PERIOD_DAYS) << " days overdue"
                     << " | Fines: " << calculateFine(bd.borrowed_id, bd.rentdate) << '\n';
                found = true;
            }
        }
    }
    if (!found)
        cout << "No overdue media." << '\n';
}
/////////////10/////////////
/////// ADD / REMOVE BORROWER ////////
void add_removeBorrower() {
    int add_remove_borrower_choice;
    Borrower b;
    vector<int> v = vector<int>();
    int id;
    bool exists = false;
    for (;;)
    {
     cout << '\n' << "***************" << '\n'
        << "1. add borrower" << '\n'
        << "2. remove borrower" << '\n'
        << "3. exit" << '\n'
        << "***************" << '\n';
     cout << "Enter number:" << endl;
     cin >> add_remove_borrower_choice;
    switch (add_remove_borrower_choice)
    {
////ADD////
    case 1:
        cin.ignore();
        cout << '\n' << "Enter name of new borrower: ";
        getline(cin, b.name);
        //sign in date (current date)
        time_t now;
        time(&now);
        b.signIn_date = DateTime(now, "%d.%m.%Y");
        //currently borrowed
        b.currently_borrowed = 0;
        //fine
        b.fine = 0.0;
        //automatically gives new borrower an ID
        //sorts system IDs by size to find largest number
        for (int i = 0;i < borrowers.size();i++) //goes through all entries
        {
            if (v.empty())
                v.push_back(borrowers[i].borrower_id);
            else
            {
                if (v.back() < borrowers[i].borrower_id) //if the ID that is read is larger than the ID that is currently last
                    v.push_back(borrowers[i].borrower_id); //then that more recent gets put last
            }
        }
        b.borrower_id = v.back() + 1; //the new system ID will be that last ID + 1
        borrowers.push_back(b);
        saveBorrowers();
        cout << '\n' << "Borrower added!";
        cout << '\n' << "Borrower ID: " << b.borrower_id << '\n';
        continue;
////REMOVE////
    case 2:
        cout << '\n' << "Note: be very sure the ID is for the book you want to remove." << '\n';
        cout << "Enter Borrower ID to remove: " << '\n';
        cin >> id;
        if (!cin)
        {
            cin.clear();
            cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        for (size_t i = 0; i < borrowers.size(); ++i)
        {
            if (borrowers[i].borrower_id == id)
            {
                exists = true;
                borrowers.erase(borrowers.begin() + i);
                cout << "Removed borrower.\n";
                saveBorrowers();
                break;
            }
        }
        if (!exists)
          cout << '\n' << "Borrower not found." << '\n';
      continue;
////exit////
    case 3:
        cout << '\n' << "Returning to main menu." << '\n';
        cin.clear();
        cin.ignore();
        break;
    default:
        cout << '\n' << "Please only enter numbers [1-3]" << '\n';
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        continue;
    }
    break;
    }
}
/////////////11/////////////
/////// SEARCH BORROWER ////////
void searchBorrower() {
   int search_borrower_choice;
   string key;
   int id;
   int borrowerid;
   for (;;)
   {
       cout << '\n' << "***************" << '\n'
           << "Search by:" << '\n'
           << "1. name" << '\n'
           << "2. exit" << '\n'
           << "***************" << '\n';
       cout << "Enter number:" << endl;
       cin >> search_borrower_choice;
       switch (search_borrower_choice)
       {
////search by name////
        case 1:
            cin.ignore();
            cout << '\n' << "Search by name: " << '\n';
            getline(cin, key); //read whole input
            cout << endl; //for nicer looking output
            for (auto& b : borrowers)
            {
                //make search case insensitive
                string tolowername = b.name;
                string tolowerinput = key;
                //converts user input to lowercase
                for (auto& x : tolowerinput)
                    x = tolower(x);
                //converts names to lowercase
                for (auto& x : tolowername)
                    x = tolower(x);
                if (tolowername.find(tolowerinput) != string::npos)
                {
                    cout << b.name << " | "                          //prints borrowers name
                    << b.borrower_id << " | "                        //prints borrowers ID
                    << b.signIn_date << '\n';                        //borrowers ID
                    borrowerid = b.borrower_id;
                   //goes through books to check if searched borrowers ID matches an ID in the "borrowed by" collumn
                   //if it does, print the title, rent date and fines
                   for (auto& bo : books)
                   {
                      for (int i = 0; i < bo.b_borrowedBy.size();i++)
                      {
                         if (bo.b_borrowedBy[i].borrowed_id == borrowerid)
                         {
                             cout << "  Books: "
                              << bo.b_title << " | "                    //prints book title
                              << "borrowed on " << bo.b_borrowedBy[i].rentdate << " | "   //prints date the borrower borrowed the book
                              << "fines: " << calculateFine(borrowerid, bo.b_borrowedBy[i].rentdate) << " Euro" << '\n'; //and the fine for that book (if it's overdue)
                         }
                      }
                   }
                   //goes through media (CD/DVD) to check if searched borrowers ID matches an ID in the "borrowed by" collumn
                   //if it does, print the title, rent date and fines
                   for (auto& m : medias)
                   {
                       for (int i = 0; i < m.m_borrowedBy.size();i++)
                       {
                           if (m.m_borrowedBy[i].borrowed_id == borrowerid)
                           {
                               cout << "  Media: "
                                  << m.m_title << " | "                    //prints media title
                                  << "borrowed on " << m.m_borrowedBy[i].rentdate << " | "   //prints date the borrower borrowed the media
                                   << "fines: " << calculateFine(borrowerid, m.m_borrowedBy[i].rentdate) << " Euro" << '\n'; //and the fine for that media (if it's overdue)
                           }
                       }
                   }
                }
            }
            cout << '\n' << "Search complete." << '\n';
            continue;
            //if there are no books it will only show "Search complete"
////exit////
        case 2:
            cout << '\n' << "Returning to main menu." << '\n';
            cin.clear();
            cin.ignore();
            break;
        default:
            cout << '\n' << "Please only enter numbers [1-2]" << '\n';
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
       }
     break;
   }
}
////////////////////////////////////////////////////////////////////////////
///////////////////// MAIN MENU //////////////////////
int main() {
    cin.clear(); //to avoid menu looping when starting program
    loadBooks();
    loadMedia();
    loadBorrowers();
    cout << "*******LIBRARY SYSTEM*******" << '\n';
    for (;;) {
        int menu_choice;
        cout << '\n' << "***** Main Menu *****" << '\n'
            << " 1. borrow/return book" << '\n'
            << " 2. search book" << '\n'
            << " 3. add/remove book" << '\n'
            << " 4. overdue books" << '\n'
            << " 5. borrow/return CD/DVD" << '\n'
            << " 6. search CD/DVD" << '\n'
            << " 7. add/remove CD/DVD" << '\n'
            << " 8. overdue CD/DVD" << '\n'
            << " 9. list of all borrowed items" << '\n'
            << "10. add/remove borrower" << '\n'
            << "11. search borrower" << '\n'
            << "12. exit" << '\n'
            << "**********************" << '\n';
        cout << '\n' << "Enter number: " << endl;
        cin >> menu_choice;
        switch (menu_choice) {
        case 1:
            borrow_returnBook();
            continue;
        case 2:
            searchBook();
            continue;
        case 3:
            add_removeBook();
            continue;
        case 4:
            overdueBook();
            continue;
        case 5:
            borrow_returnMedia();
            continue;
        case 6:
            searchMedia();
            continue;
        case 7:
            add_removeMedia ();
            continue;
        case 8:
            overdueMedia();
            continue;
        case 9:
            listAllBorrowed();
            continue;
        case 10:
            add_removeBorrower();
            continue;
        case 11:
            searchBorrower();
            continue;
        case 12:
            saveBooks();
            saveMedia();
            saveBorrowers();
            //csv are saved in each function, but will be saved when closing again for safety
            cout << "Thank you for using our services!";
            break;
        default:
            cout << '\n' << "Please only enter numbers [1-12]" << '\n';
            //idea for next 2 lines and for loop from stack overflow Andreas Wenzel
            cin.clear(); //clear fail flag
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // discard remainder of line from input stream
            continue; //goes onto next iteration of the for loop, lets user try a new input
        }
        break;//for loop doesn't repeat when input is valid
    }
    return 0;
}

