RAII ties to the scope via the destructor, which guarantees to run on every exit so resources can't leak.
Copying would make the two handle own the same file, both destructor close which causes double close crash. Moving transfers ownership from one handle to another so exactly one owner exists at all times.
Wrap any Vulkan handle that has a vkDestroy* function, instance, device, surface, swapchain, buffers.
g++ -std=c++20 -Wall -Wextra -Wpedantic -fsanitize=address,undefined -g src/main.cpp -o main && ./main