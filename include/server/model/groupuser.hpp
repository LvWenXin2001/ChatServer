#ifndef _GROUPUSER_H_
#define _GROUPUSER_H_

#include "user.hpp"

class GroupUser : public User
{
public:
    // GroupUser(/* args */);
    // ~GroupUser();

    void setRole(string role){
        this->role = role;
    }
    string getRole(){
        return role;
    }

    private:
    string role;
};





#endif