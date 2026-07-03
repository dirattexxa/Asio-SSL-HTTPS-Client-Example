#include <iostream>
#include <vector>
#include <memory>
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>

using namespace boost;
using namespace boost::asio;

int main() {
    asio::io_context io;
    asio::ssl::context ssl_context(asio::ssl::context::tls);
    
    ssl_context.set_options(asio::ssl::context::default_workarounds 
                            | asio::ssl::context::no_sslv2 
                            | asio::ssl::context::no_sslv3);

    ip::tcp::endpoint endpoint(ip::make_address("142.251.1.100"), 443);

    auto ssl_socket = std::make_shared<asio::ssl::stream<asio::ip::tcp::socket>>(io, ssl_context);
    auto buff = std::make_shared<std::vector<char>>(1024);

    ssl_socket->lowest_layer().async_connect(endpoint, [ssl_socket, buff](const boost::system::error_code& ec) {
        if (!ec) {
            ssl_socket->async_handshake(asio::ssl::stream_base::client, [ssl_socket, buff](const boost::system::error_code& error) {
                if (!error) {
                    asio::async_write(*ssl_socket, asio::buffer("GET / HTTP/1.1\r\nHost: google.com\r\nConnection: close\r\n\r\n"), [ssl_socket, buff](const boost::system::error_code& write_error, std::size_t bytes) {
                        if (!write_error) {
                            ssl_socket->async_read_some(asio::buffer(*buff), [ssl_socket, buff](const boost::system::error_code& read_error, std::size_t bytes_transferred) {
                                if (!read_error) {
                                    std::cout << "Server answer:\n";
                                    std::cout.write(buff->data(), bytes_transferred);
                                } else {
                                    std::cout << "Error reading " << read_error.message() << std::endl;
                                }
                            });
                        } else {
                            std::cout << "Error " << write_error.message() << std::endl;
                        }
                    });
                } else {
                    std::cout << "Error " << error.message() << std::endl;
                }
            });
        } else {
            std::cout << "Error " << ec.message() << std::endl;
        }
    });

    io.run();
    return 0;
}
