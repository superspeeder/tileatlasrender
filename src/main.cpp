//
// Created by andy on 6/5/2026.
//
#include "spdlog/spdlog.h"
#include "app.hpp"

#include <CLI/CLI.hpp>

int main(int argc, char *argv[]) {
    CLI::App cli{"Tool for generating simple texture atlases and doing large tiled renders of images using those atlases."};
    argv = cli.ensure_utf8(argv);

    cli.require_subcommand(1, 1);
    cli.set_help_flag();
    cli.set_help_all_flag("-h,--help", "Print this help message");

    bool                  opt_val_verbose       = false;
    std::filesystem::path opt_val_atlas_src_dir = "source_images/", opt_val_atlas_output_dir = "atlases/";
    uint32_t              opt_val_atlas_tile_size = 89, opt_val_atlas_size = 2048;

    auto *opt_verbose = cli.add_flag("-v,--verbose", opt_val_verbose, "Enable verbose logging");

    auto *build_atlas_cmd      = cli.add_subcommand("build-atlas", "Run the atlas builder tool");
    auto *opt_atlas_src_dir    = build_atlas_cmd->add_option("-s,--source", opt_val_atlas_src_dir, "Source directory");
    auto *opt_atlas_output_dir = build_atlas_cmd->add_option("-o,--output", opt_val_atlas_output_dir, "Atlas output path");
    auto *opt_atlas_tile_size  = build_atlas_cmd->add_option("-t,--tile-size", opt_val_atlas_tile_size, "Tile size");
    auto *opt_atlas_size       = build_atlas_cmd->add_option("-S,--atlas-size", opt_val_atlas_size,
                                                             "Maximum atlas size"); // may not be able to generate an atlas of this size, but won't generate one larger than this.

    try {
        cli.parse(argc, argv);
    } catch (const CLI::ParseError &e) {
        return cli.exit(e);
    }

    if (opt_val_verbose) {
        spdlog::set_level(spdlog::level::debug);
    }

    App app{};

    if (build_atlas_cmd->parsed()) {
        app.set_atlas_max_size(opt_val_atlas_size);
        app.set_tile_size(opt_val_atlas_tile_size);
        app.set_atlas_output_dir(opt_val_atlas_output_dir);
        app.set_texture_source_dir(opt_val_atlas_src_dir);
        app.build_atlases();
    }
    return 0;
}
