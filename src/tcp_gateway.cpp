#include "order_protocol.hpp"

#include <sys/socket.h>
#include <cstdio>
#include <unistd.h>
#include <iostream>
#include <netinet/in.h>
#include <array>
#include <cstdint>
#include <vector>
#include <span>
#include <cerrno>
#include <csignal>

bool send_all(int fd, std::span<const std::uint8_t> bytes)
{
    while (!bytes.empty())
    {
        const auto sent = ::send(fd, bytes.data(), bytes.size(), 0);
        if (sent == -1 && errno == EINTR)
        {
            continue;
        }
        if (sent <= 0)
        {
            return false;
        }

        // Advance bytes past the data that was sent.
        bytes = bytes.subspan(static_cast<std::size_t>(sent));
    }

    return true;
}

bool send_order_response(int fd, OrderId id, std::span<const Trade> trades)
{
    const auto accepted = encode_accepted(id, trades.size());
    if (!send_all(fd, accepted))
    {
        return false;
    }
    for (const auto &trade : trades)
    {
        if (!send_all(fd, encode_fill(trade)))
        {
            return false;
        }
    }
    return true;
}

void handle_client(const int accept_fd, OrderBook &book)
{
    std::array<std::uint8_t, 4096> chunk{};
    std::vector<std::uint8_t> receive_buffer{};

    bool keep_receiving = true;
    while (keep_receiving)
    {
        const auto received = ::recv(accept_fd, chunk.data(), chunk.size(), 0);

        if (received == 0)
        {
            break;
        }

        if (received == -1)
        {
            std::perror("receive");
            break;
        }

        receive_buffer.insert(
            receive_buffer.end(),
            chunk.begin(),
            chunk.begin() + received);

        std::vector<DecodedOrder> orders;
        const auto status = drain_new_orders(receive_buffer, orders);

        for (const auto &order : orders)
        {
            if (!(order.order.has_value()))
            {
                if (!send_all(accept_fd, encode_rejected(order.id)))
                {
                    keep_receiving = false;
                    break;
                }
                else
                {
                    continue;
                }
            }
            std::vector<Trade> trades = book.submit(*order.order);
            if (!send_order_response(accept_fd, order.id, trades))
            {
                keep_receiving = false;
                break;
            }
            std::cout << "Order id submitted: " << order.id << std::endl;
            for (const auto &trade : trades)
            {
                std::cout << "Maker ID: " << trade.maker_id << " Taker ID: " << trade.taker_id << " Price: " << trade.price << " Quantity: " << trade.quantity << std::endl;
            }
        }

        if (status == FrameStatus::MalformedHeader)
        {
            break;
        }
    }
}

int main()
{
    std::signal(SIGPIPE, SIG_IGN);
    const int listen_fd = ::socket(AF_INET, SOCK_STREAM, 0);

    if (listen_fd == -1)
    {
        std::perror("socket");
        return 1;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(9000);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    const int bind_result = ::bind(
        listen_fd,
        reinterpret_cast<const sockaddr *>(&address),
        sizeof(address));

    if (bind_result == -1)
    {
        std::perror("bind");
        return 1;
    }

    const int listen_result = ::listen(listen_fd, 16);

    if (listen_result == -1)
    {
        std::perror("listen");
        return 1;
    }

    OrderBook book;
    while (true)
    {
        const int accept_fd = ::accept(listen_fd, nullptr, nullptr);

        if (accept_fd == -1)
        {
            if (errno == EINTR)
            {
                continue;
            }
            std::perror("accept");
            ::close(listen_fd);
            return 1;
        }

        std::cout << "Client connected" << std::endl;
        handle_client(accept_fd, book);
        ::close(accept_fd);
    }
}