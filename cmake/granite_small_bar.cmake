# Granite (third_party/parallel-gs/Granite) leaving a small BAR heap alone. Without Resizable BAR the GPU's memory that
# the CPU writes straight into is a heap of about 256 MiB (214 MiB on an RTX 4070 under Windows, issue 293), and
# Granite marks it "budget critical". Buffers made each picture (the scene renderer's vertices, CLUTs and records,
# Granite's own uniform and vertex streams) asked for it as LinkedDeviceHost or LinkedDeviceHostPreferDevice; once
# its one 64 MiB block was full, every new block asked for failed after a garbage collection and two budget queries,
# fell back to host or device memory, and logged 8 warnings: about 32 times a second in the player's log. With this
# edit those two domains pick a memory type on a budget-critical heap only when no other type fits: they go straight
# to what the fallback gave (host memory for LinkedDeviceHost, device memory with an upload for ...PreferDevice). With
# Resizable BAR no heap is budget critical and nothing changes. Made in Granite's checkout at configure, as the other
# granite_*.cmake. Run after kf4_granite_dynamic_state (it defines kf4_granite_replace).

function(kf4_granite_small_bar granite)
    kf4_granite_replace(${granite}/vulkan/memory_allocator.hpp
        "\tvoid get_memory_budget(HeapBudget *heaps);\n"
        "\tvoid get_memory_budget(HeapBudget *heaps);\n\tbool heap_is_budget_critical(uint32_t heap) const { return memory_heap_is_budget_critical[heap]; } // (holyland)\n")
    kf4_granite_replace(${granite}/vulkan/device.cpp
        "\tfor (auto &p : prio)\n\t{\n\t\tuint32_t index = find_memory_type(p, mask);\n\t\tif (index != UINT32_MAX)\n\t\t\treturn index;\n\t}\n\n\treturn UINT32_MAX;\n}\n\nuint32_t Device::find_memory_type(ImageDomain domain, uint32_t mask) const\n"
        "\t// (holyland) a small BAR heap is left alone while another type fits: its blocks run out, and each failed block\n\t// costs a garbage collection before the fallback (cmake/granite_small_bar.cmake)\n\tif (domain == BufferDomain::LinkedDeviceHost || domain == BufferDomain::LinkedDeviceHostPreferDevice)\n\t{\n\t\tuint32_t roomy = mask;\n\t\tfor (uint32_t i = 0; i < mem_props.memoryTypeCount; i++)\n\t\t\tif (managers.memory.heap_is_budget_critical(mem_props.memoryTypes[i].heapIndex))\n\t\t\t\troomy &= ~(1u << i);\n\t\tfor (auto &p : prio)\n\t\t{\n\t\t\tuint32_t index = find_memory_type(p, roomy);\n\t\t\tif (index != UINT32_MAX)\n\t\t\t\treturn index;\n\t\t}\n\t}\n\n\tfor (auto &p : prio)\n\t{\n\t\tuint32_t index = find_memory_type(p, mask);\n\t\tif (index != UINT32_MAX)\n\t\t\treturn index;\n\t}\n\n\treturn UINT32_MAX;\n}\n\nuint32_t Device::find_memory_type(ImageDomain domain, uint32_t mask) const\n")
endfunction()
