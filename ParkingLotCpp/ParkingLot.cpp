#include<bits/stdc++.h>
using namespace std;

using TimePoint = chrono::system_clock::time_point;

enum class SpotType{ COMPACT, MEDIUM, LARGE };

enum class VehicleType{ BIKE, CAR, TRUCK };

enum class SpotStatus{ AVAILABLE, OCCUPIED, INACTIVE };

enum class TicketStatus{ ACTIVE, COMPLETED };

string timeToString(TimePoint tp) {
    time_t t = chrono::system_clock::to_time_t(tp);

    stringstream ss;
    ss << put_time(localtime(&t), "%Y-%m-%d %H:%M:%S");

    return ss.str();
}

string spotStatusToString(SpotStatus status){
    switch (status)
    {
    case SpotStatus::AVAILABLE:
        return "AVAILABLE";
    case SpotStatus::INACTIVE:
        return "INACTIVE";
    case SpotStatus::OCCUPIED:
        return "OCCUPIED";
    default:
        return "";
    }
}

vector<SpotType> getCompatibleSpotTypes(VehicleType type){
    switch (type)
    {
    case VehicleType::BIKE:
        return {SpotType::COMPACT};
    case VehicleType::CAR:
        return {SpotType::MEDIUM};
    case VehicleType::TRUCK:
        return {SpotType::LARGE};
    default:
        return {};
    }
}


class Spot{
private:
    int spotNumber;
    SpotType type;
    SpotStatus status;

public:
    Spot(int spotNumber, SpotType type): spotNumber(spotNumber), type(type), status(SpotStatus::AVAILABLE) {}

    int getSpotNumber() { return spotNumber; }
    SpotStatus getStatus() { return status; }

    bool isOccupied(){
        return status == SpotStatus::OCCUPIED;
    }

    bool occupy(){
        if(status != SpotStatus::AVAILABLE){
            return false;
        }
        status = SpotStatus::OCCUPIED;
        return true;
    }

    bool vacate(){
        if(status != SpotStatus::OCCUPIED){
            return false;
        }
        status = SpotStatus::AVAILABLE;
        return true;
    }

    bool markInactive(){
        if(status != SpotStatus::AVAILABLE){
            return false;
        }
        status = SpotStatus::INACTIVE;
        return true;
    }
};


struct Vehicle{
    VehicleType type;
    string vehicleNumber;
};


class Floor{
private:
    int floorNumber;
    map<SpotType, vector<Spot>> spots;

public:
    Floor(int floorNumber): floorNumber(move(floorNumber)){}

    bool isValidSpot(SpotType type, int spotNumber){
        auto it = spots.find(type);
        return it != spots.end() &&
            spotNumber >= 0 &&
            spotNumber < it->second.size();
    }

    pair<int,int> addSpotsByType(SpotType type, int count){
        int first = -1, last = -1; 
        for(int i = 0; i<count; i++){
            int spotNumber = addSpot(type);
            if(first == -1) first = spotNumber;
            last = spotNumber;
        }
        return {first, last};
    }

    int addSpot(SpotType type){
        int spotNumber = spots[type].size();
        Spot spot(spotNumber, type);
        spots[type].push_back(move(spot));
        return spotNumber;
    }

    int findAndOccupySpot(SpotType type){
        for(auto & spot : spots[type]){
            if(spot.getStatus() == SpotStatus::AVAILABLE){
                spot.occupy(); 
                return spot.getSpotNumber();
            }
        }
        return -1;
    }

    bool vacateSpot(SpotType type, int spotNumber){
        if(!isValidSpot(type, spotNumber)) return false;
        return spots[type][spotNumber].vacate();
    }
};


class Ticket{
private:
    TicketStatus status;
    string vehicleNumber;
    SpotType spotType;
    int spotNumber;
    int floor;
    TimePoint entryTime;
    TimePoint exitTime;

public:
    Ticket(SpotType type, int spot, int floor, string vehicleNumber){
        this->spotType = type;
        this->spotNumber = spot;
        this->floor = floor;
        this->status = TicketStatus::ACTIVE;
        this->vehicleNumber = vehicleNumber;
        entryTime = chrono::system_clock::now();
    }

    void markExit(){
        exitTime = chrono::system_clock::now();
        this->status = TicketStatus::COMPLETED;
    }

    TimePoint getEntryTime(){ return entryTime; }
    TimePoint getExitTime(){ return exitTime; }
    string getVehicleNubmer() { return vehicleNumber;}
    int getSpotNumber(){ return spotNumber; }
    SpotType getSpotType(){ return spotType; }
    int getFloor(){ return floor; }
    TicketStatus getStatus(){return status;}
};


class Bill{
private: 
    long long billNumber;
    string vehicleNumber;
    int floor;
    int spotNumber;
    string entryTime;
    string exitTime;
    double fee;

public:
    Bill(long long billNumber, string vehicleNumber, int floor, int spotNumber, string entryTime, string exitTime, double fee){
        this->billNumber = billNumber;
        this->vehicleNumber = vehicleNumber;
        this->floor = floor;
        this->spotNumber = spotNumber;
        this->entryTime = entryTime;
        this->exitTime = exitTime;
        this->fee = fee;
    }

    void print(){
        cout << "Bill Generated " << billNumber << endl;
        cout << "Vehicle Number " << vehicleNumber << endl;
        cout << "Spot Nubmer " << spotNumber << endl;
        cout << "Entry Time " << entryTime << endl;
        cout << "Exit Time " << exitTime << endl;
        cout << "Parking fee " << fee << endl;
    }
};


// Utility class, prevent initiation
class BillGenerator{
private:
    inline static long long billNumber = 1;
    inline static double perHourRate = 10.0;
    BillGenerator(){}

    static double calculateParkingFee(chrono::system_clock::time_point entry, chrono::system_clock::time_point exit){
        auto seconds = chrono::duration_cast<chrono::seconds>(
            exit - entry
        ).count();

        long long hours = (seconds + 3599) / 3600;
        return perHourRate * hours;
    }


public:
    
    static Bill generateBill(Ticket ticket){
        double fee = calculateParkingFee(ticket.getEntryTime(), ticket.getExitTime());
        return Bill(billNumber++, ticket.getVehicleNubmer(), ticket.getFloor(), ticket.getSpotNumber(), timeToString(ticket.getEntryTime()), timeToString(ticket.getExitTime()), fee);
    }
};


// MUST BE SINGLETON class
class ParkingLot{
private:
    vector<Floor> floors;

public:
    int addFloor(){
        int flrNumber = floors.size();
        Floor floor(flrNumber);
        floors.push_back(move(floor));
        return flrNumber;
    }

    pair<int,int> addSpots(SpotType type, int count, int floor){
        return floors[floor].addSpotsByType(type, count);
    }

    Ticket parkVehicle(VehicleType type, string vehicleNumber){
        int assignedSpotNumber = -1;
        int assignedFloor = -1;
        SpotType assignedSpotType;
        bool found = false;
        for(int i = 0; i < floors.size(); i++){
            Floor & flr = floors[i];

            for(auto & compatibleSpotType : getCompatibleSpotTypes(type)){
                assignedSpotNumber = flr.findAndOccupySpot(compatibleSpotType);
                if(assignedSpotNumber != -1){
                    assignedFloor = i;
                    assignedSpotType = compatibleSpotType;
                    found = true;
                    break;
                }
            }

            if(found) break;
        }

        if(assignedSpotNumber == -1){
            throw std::runtime_error("No spot available for this vehicle type");
        }

        return Ticket(assignedSpotType, assignedSpotNumber, assignedFloor, vehicleNumber);
    }

    Bill exitVehicle(Ticket & ticket){
        if(ticket.getStatus() != TicketStatus::ACTIVE){
            throw std::runtime_error("Invalid exit, Ticket is not active");
        }
        ticket.markExit();
        int floorNumber = ticket.getFloor();
        if(floorNumber < 0 || floorNumber >= floors.size()){
            throw std::runtime_error("invalid ticket");
        }
        bool vacatedSpot = floors[floorNumber].vacateSpot(ticket.getSpotType(), ticket.getSpotNumber());
        if(!vacatedSpot){
            throw std::runtime_error("error while vacating spot");
        }
        return BillGenerator::generateBill(ticket);
    }
};


int main() {
    ParkingLot parkingLot;

    int ground = parkingLot.addFloor();
    parkingLot.addSpots(SpotType::COMPACT, 1, ground);
    parkingLot.addSpots(SpotType::MEDIUM, 1, ground);
    parkingLot.addSpots(SpotType::LARGE, 1, ground);

    cout << "\nTEST 1: Park bike\n";
    Ticket bike = parkingLot.parkVehicle(VehicleType::BIKE, "BIKE-001");
    cout << "PASS\n";

    cout << "\nTEST 2: Park car\n";
    Ticket car = parkingLot.parkVehicle(VehicleType::CAR, "CAR-001");
    cout << "PASS\n";

    cout << "\nTEST 3: Park truck\n";
    Ticket truck = parkingLot.parkVehicle(VehicleType::TRUCK, "TRUCK-001");
    cout << "PASS\n";

    cout << "\nTEST 4: No available spot\n";
    try {
        parkingLot.parkVehicle(VehicleType::CAR, "CAR-002");
        cout << "FAIL\n";
    } catch (const exception& e) {
        cout << "PASS: " << e.what() << '\n';
    }

    cout << "\nTEST 5: Valid exit\n";
    try {
        Bill bill = parkingLot.exitVehicle(car);
        bill.print();
        cout << "PASS\n";
    } catch (const exception& e) {
        cout << "FAIL: " << e.what() << '\n';
    }

    cout << "\nTEST 6: Reuse vacated spot\n";
    Ticket car2 = parkingLot.parkVehicle(VehicleType::CAR, "CAR-002");
    cout << "PASS\n";

    cout << "\nTEST 7: Duplicate exit using original ticket\n";
    try {
        parkingLot.exitVehicle(car);
        cout << "FAIL: Duplicate exit accepted\n";
    } catch (const exception& e) {
        cout << "Current implementation: " << e.what() << '\n';
    }

    cout << "\nTEST 8: Exit remaining tickets\n";
    parkingLot.exitVehicle(bike);
    parkingLot.exitVehicle(truck);
    parkingLot.exitVehicle(car2);
    cout << "PASS\n";

    return 0;
}
