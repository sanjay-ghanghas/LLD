#include<bits/stdc++.h>
#include<shared_mutex>
using namespace std;

// interface
class OutputStrategy{
public:
    virtual void outputLog(const string & message) const = 0;
    virtual ~OutputStrategy() = default;

    // no need to delete copy constructor and assignement operator because interface is stateless.
    // we need to do that in case of any abstract class containing some states..(say pointer to some data)
};


class ConsoleOutputStrategy: public OutputStrategy {
private:
    mutable mutex mtx;
public:
    // const means it can not modify the object.
    void outputLog(const string & message) const override {
        lock_guard lock(mtx);
        cout << message << endl;
    }
};


class FileOutputStrategy: public OutputStrategy {
private: 
    mutable mutex mtx;
    string fileName_;
    string fileLocation_;
    
public:
    explicit FileOutputStrategy (string fileName, string fileLocation) : fileName_(fileName), fileLocation_(fileLocation){}
    void outputLog(const string & message) const override{
        // output to the file
        // throw error is not failed to create/write to the file. 
        lock_guard lock(mtx);
        cout<< "writing to file : " << message << endl;
    }
};



class Logger{
private:
    mutable shared_mutex levelMtx;
    mutable shared_mutex strategyMtx;

    int logLevel;
    vector<shared_ptr<OutputStrategy>> strategies;

    Logger(){
        logLevel = 1;
        // prevent initialization
    }

    // prevent copy constructor and assignement operator as well. 
    Logger(const Logger& logger) = delete;
    Logger& operator=(const Logger & logger) = delete;

public:
    // function local static initialization is thready-safe, guaranteed by c++.
    static Logger& getInstance(){
        static Logger instance;
        return instance;
    }

    int getLogLevel() const{
        shared_lock lock(levelMtx);
        return logLevel;
    }

    void setLogLevel(int newLogLevel){
        unique_lock lock(levelMtx);
        logLevel = newLogLevel;
    }

    void addStrategy(shared_ptr<OutputStrategy> newStrategy){
        unique_lock lock(strategyMtx);
        strategies.push_back(std::move(newStrategy));
    }

    void logMessage(int msgLogLevel, const string message){
        if(msgLogLevel < getLogLevel()){
            return;
        }
        vector<shared_ptr<OutputStrategy>> snapshot;
        // only keep the lock to take the snapshot and release while I/O operations
        // here strategies is an internal managed state, so shared_ptr can be used without any harm. 
        {
            shared_lock lock(strategyMtx);
            snapshot = strategies;
        }
        for(auto & strategy : strategies){
            strategy->outputLog(message);
        }
    }
};

int main(){

    Logger& logger = Logger::getInstance();
    logger.addStrategy(make_shared<ConsoleOutputStrategy>());
    
    return 0;
}

/*

Interface  -- Logging interface (decouple internal implementation)
SingleTon -- single logger instance (simplified using function-local static initialization)
            -- fact(in c++, static variables persist throughout the program's lifetime, irrespective of where they are declared..
            static variable can be declared globally, function local, private etc. )

Multiple Output destinations -- Strategy pattern. 
controlling the output interleave -- Per strategy mutex..

Concurrent read and writing the states  -- shared_lock while reading and unique_lock while writing. 
(Log levels and output strategies)    --- 

unique_ptr ---> shared_ptr [ to avoid holding the lock while performing the I/O. Also becomes helpfull when we delete the strategies at runtime.]

Asynchronous logging  --> Bounded queue + worker thread . implement the same snapshot strategy to the worker thread and make the logger event emission synchronous.

error handling -- throw appropriate errors at individual strategies..

*/