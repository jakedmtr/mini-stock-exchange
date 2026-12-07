#pragma once

#include <vector>
#include "exchange/Order.hpp"
#include "exchange/Trade.hpp"

namespace exchange
{

// Indicates whether an order submission was accepted or rejected.
enum class SubmissionStatus
{
    Accepted,
    RejectedInvalid,  // The order failed validation.
    RejectedDuplicate  // The order ID is already in use.
};

// Describes the outcome of an order submission, including any executions.
struct SubmissionResult
{
    SubmissionStatus status;
    std::vector<Trade> trades;
    // Unfilled quantity left resting in the order book after submission.
    Quantity resting_quantity;
};

} // namespace exchange