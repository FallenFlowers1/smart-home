#ifndef SQL_H
#define SQL_H
#include <string>
#include <mysql/mysql.h>
using namespace std;
class SqlManager
{
public:
    SqlManager();
    ~SqlManager();
    bool Init(const string& host, const string& user, const string& password, const string& db, unsigned int port = 3306);
    bool InsertUser(const string &username,const string &password);
    bool queryUser(const string &username,const string &password);
    bool userExists(const string &username);
    bool UpdatePassword(const string& username, const string& newPassword);
    bool DeleteData(const string& username);
private:

MYSQL *conn;
string PATH;

};


#endif
