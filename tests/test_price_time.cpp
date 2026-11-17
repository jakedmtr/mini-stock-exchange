#include "exchange/Order.hpp"
#include "exchange/OrderBook.hpp"
#include <iostream>

using std::cout;
using std::cerr;

using namespace exchange;

// Test 1
bool testBidsCorrectPTOrder()
    // After insertion we expect the internal bid vector (in order of IDs) to be:
    // 102 -> 104 -> 103 -> 101 -> 105
{
    OrderBook book;

    const Order order1{101, Side::Buy, 100, 10};
    const Order order2{102, Side::Buy, 102, 20};
    const Order order3{103, Side::Buy, 101, 15};
    const Order order4{104, Side::Buy, 102, 5};
    const Order order5{105, Side::Buy, 100, 8};
    
    bool passed = true;

    if (
        !book.addOrder(order1) ||
        !book.addOrder(order2) ||
        !book.addOrder(order3) ||
        !book.addOrder(order4) ||
        !book.addOrder(order5))
    {
        cerr << "FAIL: Order insertion failed";
        passed = false;
    }

    if (
        book.getBids()[0].id != 102 ||
        book.getBids()[1].id != 104 ||
        book.getBids()[2].id != 103 ||
        book.getBids()[3].id != 101 ||
        book.getBids()[4].id != 105)
    {
        cerr << "FAIL: Bids not in correct price-time order";
        passed = false; 
    }

    cout << "PASS [1/X]: testBidsCorrectPTOrder\n";
    return passed;
}

// Test 2
bool testAsksCorrectPTOrder()
    // After insertion we expect the internal ask vector (in order of IDs) to be:
    // 102 -> 104 -> 103 -> 101 -> 105
{
    OrderBook book;

    const Order order1{101, Side::Sell, 100, 10};
    const Order order2{102, Side::Sell, 102, 20};
    const Order order3{103, Side::Sell, 101, 15};
    const Order order4{104, Side::Sell, 102, 5};
    const Order order5{105, Side::Sell, 100, 8};
    
    bool passed = true;

    if (
        !book.addOrder(order1) ||
        !book.addOrder(order2) ||
        !book.addOrder(order3) ||
        !book.addOrder(order4) ||
        !book.addOrder(order5))
    {
        cerr << "FAIL: Order insertion failed";
        passed = false;
    }

    if (
        book.getAsks()[0].id != 101 ||
        book.getAsks()[1].id != 105 ||
        book.getAsks()[2].id != 103 ||
        book.getAsks()[3].id != 102 ||
        book.getAsks()[4].id != 104)
    {
        cerr << "FAIL: Asks not in correct price-time order";
        passed = false; 
    }

    cout << "PASS [2/X]: testAsksCorrectPTOrder\n";
    return passed;
}

int main()
{
    // Test 1
    {
        if (!testBidsCorrectPTOrder())
        {
            cerr << "Price-time tests failed (testBidsCorrectPTOrder()\n)";
            return 1;
        }
    }

    // Test 2
    {
        if (!testAsksCorrectPTOrder())
        {
            cerr << "Price-time tests failed (testAsksCorrectPTOrder()\n)";
            return 1;
        }
    }

    cout << "\nAll price-time tests passed!\n";

    return 0;
}


// Continue from task 2 - verify fifo execution at equal prices
