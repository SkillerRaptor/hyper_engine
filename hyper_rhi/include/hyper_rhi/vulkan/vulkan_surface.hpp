/*
 * Copyright (c) 2027-present, SkillerRaptor
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <volk.h>

#include <hyper_core/result.hpp>
#include <hyper_platform/forward.hpp>

namespace he::rhi {

class VulkanDevice;
class VulkanInstance;

class VulkanSurface {
private:
    struct Swapchain {
        VkSwapchainKHR swapchain = VK_NULL_HANDLE;
        std::vector<VkImage> images;
        std::vector<VkImageView> image_views;
    };

public:
    static core::Result<VulkanSurface> create(const platform::Window &, const VulkanInstance &, const VulkanDevice &);
    ~VulkanSurface();

    VulkanSurface(const VulkanSurface &) = delete;
    VulkanSurface &operator=(const VulkanSurface &) = delete;

    VulkanSurface(VulkanSurface &&other) noexcept
        : m_instance(std::exchange(other.m_instance, VK_NULL_HANDLE))
        , m_device(std::exchange(other.m_device, VK_NULL_HANDLE))
        , m_surface(std::exchange(other.m_surface, VK_NULL_HANDLE))
        , m_swapchain(std::exchange(other.m_swapchain, VK_NULL_HANDLE))
        , m_swapchain_images(std::move(other.m_swapchain_images))
        , m_swapchain_image_views(std::move(other.m_swapchain_image_views))
    {
    }

    VulkanSurface &operator=(VulkanSurface &&other) noexcept
    {
        std::swap(m_instance, other.m_instance);
        std::swap(m_device, other.m_device);
        std::swap(m_surface, other.m_surface);
        std::swap(m_swapchain, other.m_swapchain);
        std::swap(m_swapchain_images, other.m_swapchain_images);
        std::swap(m_swapchain_image_views, other.m_swapchain_image_views);
        return *this;
    }

private:
    VulkanSurface(
        const VkInstance instance,
        const VkDevice device,
        const VkSurfaceKHR surface,
        const VkSwapchainKHR swapchain,
        std::vector<VkImage> swapchain_images,
        std::vector<VkImageView> swapchain_images_views)
        : m_instance(instance)
        , m_device(device)
        , m_surface(surface)
        , m_swapchain(swapchain)
        , m_swapchain_images(std::move(swapchain_images))
        , m_swapchain_image_views(std::move(swapchain_images_views))
    {
    }

    static core::Result<VkSurfaceKHR> create_surface(const platform::Window &, const VulkanInstance &);
    static core::Result<Swapchain>
        create_swapchain(const platform::Window &, const VulkanDevice &, VkSurfaceKHR, VkSwapchainKHR old_swapchain);
    static core::Result<VkExtent2D> choose_extent(const platform::Window &, const VulkanDevice &, VkSurfaceKHR);
    static core::Result<VkSurfaceFormatKHR> choose_surface_format(const VulkanDevice &, VkSurfaceKHR);
    static core::Result<VkPresentModeKHR> choose_present_mode(const VulkanDevice &, VkSurfaceKHR);

private:
    VkInstance m_instance;
    VkDevice m_device;

    VkSurfaceKHR m_surface;
    VkSwapchainKHR m_swapchain;
    std::vector<VkImage> m_swapchain_images;
    std::vector<VkImageView> m_swapchain_image_views;
};

} // namespace he::rhi
