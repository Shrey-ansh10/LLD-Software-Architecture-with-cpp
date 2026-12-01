/*

Problem 3: Combined SOLID Architecture (SRP + OCP + LSP + ISP + Composition) — Automated Restaurant System (Medium–Hard)

The Scenario : A modern restaurant has both human staff, robotic kitchen arms, and self-service kiosks. Previously, someone wrote a single fat interface IRestaurantEntity and a monolithic Restaurant:
        
        class IRestaurantEntity {
        public:
            virtual void takeOrder(const std::string& dishName) = 0;
            virtual void cookOrder(const std::string& dishName) = 0;
            virtual void acceptPayment(double amount) = 0;
            virtual void takeBreak() = 0;
        };    

Here are the real participants in the restaurant:

1. HumanWaiter: Takes orders and takes breaks.
2. HumanChef: Cooks orders and takes breaks.
3. RoboticKitchenArm: Cooks orders 24/7 (never takes breaks, doesn't take orders).
4. SelfServiceKiosk: Takes orders and accepts payments (never cooks, never takes breaks). Furthermore, the kiosk must support any payment method (CreditCard, UpiPayment, etc.) without being modified when new payment types are added (OCP)!



Your Task

Design and implement a clean, modular C++ solution combining everything you've learned so far:

1. ISP & LSP: Create segregated role interfaces (IOrderTaker, ICook, IBreakTaker, etc.) so that humans, robots, and kiosks only implement capabilities they genuinely have.

2. OCP & Composition: Give 'SelfServiceKiosk' (or an order checkout flow) the ability to process payments using an abstract IPaymentMethod (CardPayment, UpiPayment), so adding ApplePay later requires zero changes to the kiosk.

3. SRP Orchestration: Write clean functions/services in main() demonstrating:
    - Taking and paying for an order via SelfServiceKiosk.
    - Dispatching cooking jobs to a mixed kitchen team (vector<ICook*> containing both HumanChef and RoboticKitchenArm).
    - Triggering break time only for human staff (vector<IBreakTaker*> containing HumanWaiter and HumanChef).

*/

/*
 ------------------SOLUTION------------------

Responsibilities of the actors :
    1. Take order - IOrderTaker
    2. Take Break - IBreakTaker
    3. Cook Order - ICook
    4. Accept payment - IPayment
    
    So those 4 can be seprate Interfaces.

    The Actors :
    - Cook
    - Waiter
    - SelfServiceKiosk
    - RobotCook

    IPaymentMethod - Takes the payment method and the amount. Passed into IPayment. 

*/



#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <thread>
#include <utility>
using namespace std;


// --------PAYMENT PROCESSOR----------
class IPaymentMethod {
public:
    virtual ~IPaymentMethod() = default;
    virtual bool pay(const double amount) const = 0;
};

class CardPayment : public IPaymentMethod {
public:
    virtual ~CardPayment() = default;

    bool pay(const double amount) const override {
        printf("Your total is: %g \n", amount);
        printf("Insert or Tap or Swipe your card at payment terminal.\n");
        
        // logic to detect action and process payment
        //wait and after action proceed the payment. 
        printf("Processing payment...\n");
        std::this_thread::sleep_for(std::chrono::seconds(3)); // mimicing payment processing

        // once payment is done
        printf("Payment Sucessfull.\n");
        return true;
    }
};

class UpiPayment : public IPaymentMethod {
public:
    virtual ~UpiPayment() = default;

    bool pay(const double amount) const override {
        printf("Your total is: %g \n. Scan the QR code to proceed to pay.\n", amount);
        // logic to process payment
        printf("Processing Payment...\n");
        std::this_thread::sleep_for(std::chrono::seconds(3));

        printf("Payment Sucessfull.\n");
        return true;
    }
};

class ApplePay : public IPaymentMethod {
public:
    virtual ~ApplePay() = default;

    bool pay(const double amount) const override {
        printf("Your total is: %g \n Tap your phone at terminal to pay.\n", amount);

        printf("Processing Payment...\n");
        std::this_thread::sleep_for(std::chrono::seconds(3)); // just to mimic payment processing

        printf("Payment Sucessfull.\n");
        return true;
    }
};

// --------ORDER-------

struct Order {
    std::vector<pair<std::string, int>> orderList;
};

// ----------INTERFACE-----------

class IOrderTaker {
public:
    virtual ~IOrderTaker() = default;
    virtual void takeOrder(const Order& customerOrder) const = 0; // takes order - {Item, Quantity}
};

class IBreakTaker {
public:
    virtual ~IBreakTaker() = default;
    virtual void takeBreak(const int minutes) const = 0; // set the break time
};

class ICook {
public:
    virtual ~ICook() = default;
    virtual void cookOrder(const string& orderItem) const = 0; 
};

class IPayment {
public:
    virtual ~IPayment() = default;
    virtual void makePayment(const IPaymentMethod& paymentMethod, const double orderTotal) const = 0;
};



// ------ORDERATKER IMPLEMENTATION--------


// class OrderTaker : public IOrderTaker {
// public:
//     virtual ~OrderTaker() = default;
    
    // void takeOrder(const Order& customerOrder) const override {
    //     if(customerOrder.orderList.empty()) printf("No items in the Order.\n");
    //     else printf("Order received.\n");
    // }
// };

/*  NOTES :

-> This is called Implementation Inheritance, when waiter and kiosk inherit this implementation.

-> This is fine but the way Human waiter and Kiosk take order is different, so it's better to implement the interface in the respective entities.

-> Also in C++, multiple inheritance works best when you inherit only from pure abstract interfaces (IOrderTaker, ICook, IBreakTaker, IPayment). 
    - Mixing concrete base classes into multiple inheritance hierarchies can easily lead to tight coupling or the Diamond Problem as systems grow.
*/
// -----------------------------------------

// ---------ENTITIES IN THE RESTRAUNT----------

class HumanChef : public ICook, public IBreakTaker {
public:
    virtual ~HumanChef() = default;

    void takeBreak(const int minutes) const override {
        printf("Chef is taking %d mins break. \n", minutes);
    }

    void cookOrder(const string& orderItem) const override {
            cout << "Human Chef Cooking: " << orderItem << "\n";
    }
};

class Waiter : public IOrderTaker, public IBreakTaker {
public:
    virtual ~Waiter() = default;

    void takeOrder(const Order& customerOrder) const override {
        if(customerOrder.orderList.empty()) printf("No items in the Order.\n");
        else printf("Human waiter received the order.\n");
    }

    void takeBreak(const int minutes) const override {
        printf("Waiter is taking %d mins break. \n", minutes);
    }
};

class SelfServiceKiosk : public IOrderTaker, public IPayment {
public:
    virtual ~SelfServiceKiosk() = default;

    void takeOrder(const Order& customerOrder) const override {
        if(customerOrder.orderList.empty()) printf("No items in the Order.\n");
        else printf("Order received via Self Service Kiosk.\n");
    }

    void makePayment(const IPaymentMethod& paymentMethod, const double orderTotal) const override {
        if(paymentMethod.pay(orderTotal)) printf("Order Confirmed. Thanks.\nWait a few minutes, we'll call you when the order is ready.\n");
        else printf("Payment failed, can't proceed, please try again!.\n");
    }

};

class RobotChef : public ICook {
public:
    virtual ~RobotChef() = default;

    void cookOrder(const string& orderItem) const override {
            cout << "Robo Cooking: " << orderItem << "\n";
    }

};


// -- Dispatch Order to Kitchen staf function --

void dispatchKitchenOrder(const vector<ICook*>& kitchenTeam, const Order& order) {

    if(kitchenTeam.empty()) return;

    int n = order.orderList.size();
    int i = 0;

    while(i<n){
        for(const ICook* cook : kitchenTeam){
            if(i>=n) break;

            if(cook){
                int orderQuantity = order.orderList[i].second;
            
                while(orderQuantity>0){
                    cook->cookOrder(order.orderList[i].first);
                    orderQuantity--;    
                }
            
            i++;
            }
            
        }
    }
}

// ---------- Staff's Break Function -------

void triggerStaffBreak(const vector<IBreakTaker*>& staff, int minutes){
    
    for(IBreakTaker* breakTaker : staff){
        if(breakTaker) breakTaker->takeBreak(minutes);
    }
}


int main(){

    Order emptyOrder;
    emptyOrder.orderList = {};

    Order order_101;
    order_101.orderList = {{"Veggi delight Pizza", 1}, {"Coke - Medium", 2}, {"Pastry", 2}};

    Order order_102;
    order_102.orderList = {{"French fries",2}, {"Sprite",2}};

    // Testing SelfOrderKiosk
    SelfServiceKiosk kiosk;
    printf("---------------EMPTY ORDER--------------\n");
    kiosk.takeOrder(emptyOrder); // should print -> No items in Order
    
    printf("---------------ORDER 1--------------\n");
    kiosk.takeOrder(order_101);
    CardPayment cardpay;
    kiosk.makePayment(cardpay, 25); // passing dummy orderTotal
    
    printf("---------------ORDER 2--------------\n");
    kiosk.takeOrder(order_102);
    ApplePay applePay;
    kiosk.makePayment(applePay, 13.25);
    
    

    // Testing Cooks
    printf("---------------Preparing ORDER--------------\n");
    RobotChef roboChef;
    HumanChef humanChef;
    vector<ICook*> kitchenTeam = {&humanChef, &roboChef};
    dispatchKitchenOrder(kitchenTeam, order_101);
    dispatchKitchenOrder(kitchenTeam, order_102);
    
    
    // testing break functionality
    Waiter waiter;
    vector<IBreakTaker*> breakTakers = {&waiter, &humanChef};
    printf("----------Staff is taking break-----\n");
    triggerStaffBreak(breakTakers, 30); // trigger 30 min break for all staff


    return 0;
}
