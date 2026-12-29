
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

int main(int argc, char *argv[])
{
    const std::string mode =
        argc > 1 ? argv[1] : "success";

    if (mode != "success" &&
        mode != "failure" &&
        mode != "slow")
    {
        std::cerr << "Invalid test mode." << std::endl;
        return 2;
    }

    std::cout << "Test process started." << std::endl;

    const int delay =
        mode == "slow" ? 2000 : 500;

    for (int progress = 20; progress <= 100; progress += 20)
    {
        std::this_thread::sleep_for(
            std::chrono::milliseconds(delay)
        );

        std::cout << "Progress: "
                  << progress
                  << "%"
                  << std::endl;

        if (mode == "failure" && progress == 60)
        {
            std::cerr
                << "Simulated operation failure."
                << std::endl;

            return 1;
        }
    }

    std::cout
        << "Test process completed successfully."
        << std::endl;

    return 0;
}
