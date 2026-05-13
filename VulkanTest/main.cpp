#include "VulkanTest.hpp"

const int width = 1280;
const int height = 1080;
const std::string title = "Vulkan";

int main(void) {
	windowInfo info{ width ,height ,title };
	test t01(info);
	t01.run();

	return 0;
}