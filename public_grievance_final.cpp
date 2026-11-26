#include<bits/stdc++.h>
using namespace std;
class Citizen  
{
    protected:
    string citizenname;
    string phone;
    string address;
    int citizenID;
    static int citizenCount;
    public:
    Citizen()
    {
        citizenID=citizenCount++;
    }
    Citizen(string name,string ph,string add)
    {
        
        this->citizenname=name;
        this->phone=ph;
        this->address=add;
    }
    void adduser()
    {
        cout<<"New user added successfully!"<<endl;
    }
    void modifyuser()
    {
        cout<<"User details modified successfully!"<<endl;
    }
    void display()
    {
        cout<<"Citizen ID: "<<citizenID<<endl;
        cout<<"Citizen Name: "<<citizenname<<endl;
        cout<<"Phone Number: "<<phone<<endl;
        cout<<"Address: "<<address<<endl;
    }
};
int Citizen::citizenCount=0;  
class Grievance : public Citizen  
{
    protected:
    int grievanceID,choice,date,categoryID;
    static int grievancecount;
    string description,status,location,categoryname;
    public:
    Grievance()
    {
       grievanceID=grievancecount++;
    }
    Grievance(string descr,int d,string loc,int ch)
    {
        this->description=descr;
        this->date=d;
        this->location=loc;
        this->choice=ch;
    }
    void getgrievance()
    {
        
        switch(choice)
        {
            case 1:
            {
             this->categoryID=1001; 
             this->categoryname="Road";
             break;  
            }
            case 2:
            {
             this->categoryID=1002; 
             this->categoryname="Water supply";  
             break;  
            }
            case 3:
            {
             this->categoryID=1003;  
             this->categoryname="Drainage"; 
             break;  
            }
            case 4:
            {
             this->categoryID=1004;  
             this->categoryname="Sanitation"; 
             break;  
            }
            case 5:
            {
             this->categoryID=1005;  
             this->categoryname="Street Lights"; 
             break;  
            }
            case 6:
            {
             this->categoryID=1006;  
             this->categoryname="Waste Management"; 
             break;  
            }
            case 7:
            {
             this->categoryID=1007;  
             this->categoryname="Public Facilities"; 
             break;  
            }
            case 8:
            {
             this->categoryID=1008; 
             this->categoryname="Others";  
             break;  
            }
            default:
                cout<<"Invalid choice"<<endl;
        }
    }
    void viewstatus()
    {
     
    }

};
class Department : public Grievance
{
    int contact;
    string department_name;
    public:
    
    void display()
    {
        cout<<"\nDepartment Name : "<<categoryID;
    }

};
int Grievance::grievancecount=500;
int main()
{
    vector<Citizen> citizen;
    cout<<"Welcome to the Public Grievance Portal"<<endl;
    int choice;
    string name,new_name,new_address,address;
    string ph,new_ph;
    
    do
    {
    cout<<"choose a process"<<endl;
    cout<<"1.Add a user\n2.Modify user details\n3.Search user\n4.Display\n5.Report a grievance\n6.Exit"<<endl;
    cin>>choice;
    cin.ignore();
    switch(choice)
    {
        case 1:
        {
            string line;
            bool found=false;
            cout<<"==============================="<<endl;
            cout<<"Enter your name: ";
            getline(cin,name);
            fstream file;
            file.open("citizen details.txt",ios::app);
            while(getline(file,line))
            {
                if(line.find(name)!=string::npos)
                {
                    cout<<"\n\ncitizen already registered";
                }
                else
                {
                    cout<<"Enter your phone number: ";
                    cin>>ph;
                    cin.ignore();
                    cout<<"Enter your address: ";
                    getline(cin,address);
                    cout<<"==============================="<<endl;
                    file<<"Name : "<<name<<" Phone : "<<ph<<" Address : "<<address<<endl;
                    file.close();
                    citizen.emplace_back (name,ph,address);
                    citizen.adduser();
                }
            }
            file.close();
            break;
        }
        case 2:
        {
            string line;
            bool found=false;
            fstream file1,file2;
            file1.open("citizen details.txt",ios::app);
            file2.open("temp.txt",ios::app);
            cout<<"==============================="<<endl;
            cout<<"Enter the name which you want to modify : ";
            cin>>name;
            while(getline(file1,line))
            {
                if(line.find(name)!=string::npos)
                {
                   found=true;
                   cout<<"Enter your modified name: ";
                   getline(cin,new_name);
                   cout<<"Enter your modified phone number: ";
                   cin>>new_ph;
                   cin.ignore();
                   cout<<"Enter your modified address: ";
                   getline(cin,new_address);
                   cout<<"==============================="<<endl;
                   file2<<"Name : "<<new_name<<" Phone : "<<new_ph<<" Address : "<<new_address<<endl;

                }
                else cout<<"\nCitizen not found. you can add new citizen.";
                file1.close();
                file2.close();
                if(found)
                {
                    remove("citizen details.txt");
                    rename("temp.txt","citizen details.txt");
                }
                else remove("temp.txt");
            }
            citizen.push_back(name,ph,address);
            citizen.modifyuser();
            break;
        }
        case 3:
        {
            ifstream file1;
            file1.open("citizen details.txt");
            string line;
            cout<<"Enter your name to search: ";
            getline(cin,name);
            bool found=false;
            while(getline(file1,line))
            {
                if(line.find(name)!=string::npos)
                {
                    cout<<"User found: "<<line<<endl;
                    found=true;
                    break;
                }
            }
            if(!found)
            {
                cout<<"User not found"<<endl;
            }
            file1.close();
            break;
        }
        case 4:
        {
            Citizen c1(name,ph,address);
            c1.display();
            break;
        }
        case 5:
        {
        int choice,date;   
        string description,status,location;
            cout<<"\n\nChoose your category of grievance"<<endl;
            cout<<"1. Road\n2. Water supply\n3. Drainage\n4. Sanitation\n5. Street Lights\n6. Waste Management\n7. Public Facilities\n8. Others"<<endl;
            cout<<"\nEnter your choice: ";
            cin>>choice;
            cin.ignore();
            cout<<"Enter the description of your grievance  : "; 
            getline(cin,description);
            cout<<"Enter the location of your grievance  : ";
            getline(cin,location);
            cout<<"Enter the date of greivance (DD-MM-YYYY) : ";
            cin>>date;
            ofstream file1;
            file1.open("citizen details.txt",ios::app);
            file1<<"Description : "<<description<<endl<<" Date : "<<date<<endl<<" Location : "<<location<<endl;
            file1.close();
            Grievance g1(description,date,location,choice);
            g1.getgrievance();
            break;

        }
        
    }
  }while(choice!=6);
     
  Department d1;
    d1.display();
    
    
    return 0;
}