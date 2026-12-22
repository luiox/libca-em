local source_handler = import("libca.em_source_handler")

function get_handler()
    return source_handler.make({
        name = "em_bus",
        deps = {"em_base"},
        sources = {"soft_i2c.c"}
    })
end
