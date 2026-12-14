#include "exchange/Exchange.hpp"

#include <iostream>
#include <vector>
#include <sstream>
#include <string>
#include <charconv>
#include <system_error>
#include <iomanip>
#include <limits>

using std::cerr;
using std::cout;

bool readPositiveInteger(std::istream &input, auto &value)
// Helper function for reading numbers.
{
    std::string arg;

    if (!(input >> arg))
    {
        return false;
    }

    const char *start = arg.data();
    const char *end = arg.data() + arg.size();

    const auto result = std::from_chars(start, end, value);

    return result.ec == std::errc{} &&
           result.ptr == end &&
           value > 0;
}

void printOrders(const std::vector<exchange::Order> &orders)
{
    if (orders.empty())
    {
        cout << "(empty)\n";
        return;
    }

    constexpr int width = 20;

    cout << std::setw(width) << "Order ID" << " | "
         << std::setw(width) << "Price" << " | "
         << std::setw(width) << "Quantity" << '\n';

    for (const auto &order : orders)
    {
        cout << std::setw(width) << order.id << " | "
             << std::setw(width) << order.price_ticks << " | "
             << std::setw(width) << order.quantity << '\n';
    }
}

void printTrades(const std::vector<exchange::TradeRecord> &records)
{
    if (records.empty())
    {
        cout << "No trades recorded.\n";
        return;
    }

    constexpr int width = 20;

    constexpr auto max_volume = std::numeric_limits<exchange::Quantity>::max();

    exchange::Quantity total_volume{};
    bool volume_overflow = false;

    cout << std::setw(width) << "Ticker" << " | "
         << std::setw(width) << "Buy ID" << " | "
         << std::setw(width) << "Sell ID" << " | "
         << std::setw(width) << "Price" << " | "
         << std::setw(width) << "Quantity" << '\n';

    for (const auto &record : records)
    {
        cout << std::setw(width) << record.symbol << " | "
             << std::setw(width) << record.trade.buy_order_id << " | "
             << std::setw(width) << record.trade.sell_order_id << " | "
             << std::setw(width) << record.trade.price_ticks << " | "
             << std::setw(width) << record.trade.quantity << '\n';

        if (volume_overflow)
        {
            continue;
        }

        if (record.trade.quantity > max_volume - total_volume)
        {
            volume_overflow = true;
            continue;
        }

        total_volume += record.trade.quantity;
    }

    cout << "\nTotal trades: " << records.size() << '\n';

    if (volume_overflow)
    {
        cout << "Total volume: exceeds supported range\n";
    }
    else
    {
        cout << "Total volume: " << total_volume << '\n';
    }
}

namespace
{

void printHelp()
{
    cout << R"(Available commands:
  add <ticker>                              Register a stock.
  buy <ticker> <id> <price> <quantity>      Submit a buy order.
  sell <ticker> <id> <price> <quantity>     Submit a sell order.
  cancel <ticker> <id>                      Cancel a resting order.
  book <ticker>                             Show a stock's order book.
  trades [ticker]                           Show a stock's or the exchange's trade history.
  help                                      Show available commands.
  quit                                      Exit the exchange.
)";
}

[[nodiscard]] bool expectEnd(std::istream &input,
                             const char *error = "Too many arguments.")
{
    std::string extra;

    if (input >> extra)
    {
        cerr << "Error: " << error << '\n';
        return false;
    }

    return true;
}

void handleAdd(exchange::Exchange &market, std::istream &input)
{
    std::string ticker;

    if (!(input >> ticker))
    {
        cerr << "Error: Missing stock symbol.\n";
        return;
    }

    if (!expectEnd(input))
    {
        return;
    }

    if (market.addStock(ticker))
    {
        cout << "Stock " << ticker << " added successfully.\n";
    }
    else
    {
        cerr << "Error adding stock " << ticker << ".\n";
    }
}

void printSubmission(exchange::OrderId id,
                     const exchange::SubmissionResult &result)
{
    switch (result.status)
    {
    case exchange::SubmissionStatus::RejectedDuplicate:
        cerr << "Error: Order ID " << id << " already exists.\n";
        return;

    case exchange::SubmissionStatus::RejectedInvalid:
        cerr << "Error: Invalid order.\n";
        return;

    case exchange::SubmissionStatus::Accepted:
        cout << "Order " << id << " accepted.\n";
        break;
    }

    for (const auto &trade : result.trades)
    {
        cout << "Trade: BUY ID #" << trade.buy_order_id
             << " | SELL ID #" << trade.sell_order_id
             << " | Price: " << trade.price_ticks
             << " | Quantity: " << trade.quantity << '\n';
    }

    cout << "\nTrades executed: " << result.trades.size() << '\n'
         << "Resting quantity: " << result.resting_quantity << '\n';
}

void handleOrder(exchange::Exchange &market,
                 std::istream &input,
                 exchange::Side side)
{
    std::string ticker;
    exchange::Order order{};
    order.side = side;

    if (!(input >> ticker) ||
        !readPositiveInteger(input, order.id) ||
        !readPositiveInteger(input, order.price_ticks) ||
        !readPositiveInteger(input, order.quantity))
    {
        cerr << "Error: Missing or invalid arguments.\n";
        return;
    }

    if (!expectEnd(input))
    {
        return;
    }

    const auto result = market.submitOrder(ticker, order);

    if (!result)
    {
        cerr << "Stock " << ticker << " does not exist.\n";
        return;
    }

    printSubmission(order.id, *result);
}

void handleCancel(exchange::Exchange &market, std::istream &input)
{
    std::string ticker;
    exchange::OrderId id{};

    if (!(input >> ticker) || !readPositiveInteger(input, id))
    {
        cerr << "Error: Missing or invalid arguments.\n";
        return;
    }

    if (!expectEnd(input))
    {
        return;
    }

    switch (market.cancelOrder(ticker, id))
    {
    case exchange::CancelStatus::StockNotFound:
        cerr << "Error: Stock " << ticker << " does not exist.\n";
        break;

    case exchange::CancelStatus::OrderNotFound:
        cerr << "Error: Order " << id << " does not exist.\n";
        break;

    case exchange::CancelStatus::Cancelled:
        cout << "Order " << id << " cancelled successfully.\n";
        break;
    }
}

void handleBook(const exchange::Exchange &market, std::istream &input)
{
    std::string ticker;

    if (!(input >> ticker))
    {
        cerr << "Error: Missing or invalid arguments.\n";
        return;
    }

    if (!expectEnd(input))
    {
        return;
    }

    const auto *book = market.findOrderBook(ticker);

    if (!book)
    {
        cerr << "Error: Order book " << ticker << " does not exist.\n";
        return;
    }

    cout << "\nOrder Book: " << ticker << "\n\nBIDS\n";
    printOrders(book->getBids());

    cout << "\nASKS\n";
    printOrders(book->getAsks());

    const auto bid = book->bestBid();
    const auto ask = book->bestAsk();

    const auto formatPrice = [](const auto &price)
    {
        return price ? std::to_string(*price) : "N/A";
    };

    cout << "\nBest bid: " << formatPrice(bid) << '\n'
         << "Best ask: " << formatPrice(ask) << '\n'
         << "Spread: " << (bid && ask ? std::to_string(*ask - *bid) : "N/A") << '\n';
}

void handleTrades(const exchange::Exchange &market, std::istream &input)
{
    std::string ticker;

    if (!(input >> ticker))
    {
        cout << "\nTrade History\n";
        printTrades(market.tradeHistory());
        return;
    }

    if (!expectEnd(input))
    {
        return;
    }

    if (!market.hasStock(ticker))
    {
        cerr << "Error: Stock " << ticker << " does not exist.\n";
        return;
    }

    cout << "\nTrade History - " << ticker << '\n';
    printTrades(market.tradeHistory(ticker));
}

} // namespace

int main()
{
    exchange::Exchange market;
    std::string line;

    cout << "Mini Stock Exchange\n"
         << "Type 'help' for available commands.\n";

    while (true)
    {
        cout << "\nexchange> ";

        if (!std::getline(std::cin, line))
        {
            break;
        }

        std::istringstream input{line};
        std::string command;

        if (!(input >> command))
        {
            continue;
        }

        if (command == "quit")
        {
            if (expectEnd(input, "'quit' takes no arguments."))
            {
                break;
            }
        }
        else if (command == "help")
        {
            if (expectEnd(input, "'help' takes no arguments."))
            {
                printHelp();
            }
        }
        else if (command == "add")
        {
            handleAdd(market, input);
        }
        else if (command == "buy")
        {
            handleOrder(market, input, exchange::Side::Buy);
        }
        else if (command == "sell")
        {
            handleOrder(market, input, exchange::Side::Sell);
        }
        else if (command == "cancel")
        {
            handleCancel(market, input);
        }
        else if (command == "book")
        {
            handleBook(market, input);
        }
        else if (command == "trades")
        {
            handleTrades(market, input);
        }
        else
        {
            cerr << "Error: Command '" << command << "' not recognised."
                 << " Type 'help' for available commands.\n";
        }
    }

    return 0;
}
