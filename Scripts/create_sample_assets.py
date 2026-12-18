# Copyright 2026 pafuhana1213. All Rights Reserved.
# Run: UnrealEditor-Cmd.exe <absolute uproject path> -run=pythonscript -script=<absolute path to this file> -EnablePlugins=PythonScriptPlugin -unattended -nop4 -nosplash

import unreal


ROOT = "/Game/PropertyTypeNavigatorSample"


def get_or_create(name, asset_class, factory):
    path = f"{ROOT}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        asset = unreal.EditorAssetLibrary.load_asset(path)
        if not asset or not isinstance(asset, asset_class):
            raise TypeError(f"Existing asset has the wrong type: {path}")
        unreal.log(f"Reusing {path}")
        return asset

    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, ROOT, asset_class, factory)
    if not asset:
        raise RuntimeError(f"Could not create {path}")
    unreal.log(f"Created {path}")
    return asset


def main():
    if not unreal.EditorAssetLibrary.does_directory_exist(ROOT):
        if not unreal.EditorAssetLibrary.make_directory(ROOT):
            raise RuntimeError(f"Could not create directory: {ROOT}")
        unreal.log(f"Created directory {ROOT}")

    action_factory = unreal.BlueprintFactory()
    action_factory.set_editor_property("parent_class", unreal.PTNSampleAction)
    action_bp = get_or_create("BP_SampleAction_Custom", unreal.Blueprint, action_factory)

    actor_factory = unreal.BlueprintFactory()
    actor_factory.set_editor_property("parent_class", unreal.Actor)
    actor_bp = get_or_create("BP_SampleActor", unreal.Blueprint, actor_factory)

    user_struct = get_or_create("S_SampleUserStruct", unreal.UserDefinedStruct, unreal.StructureFactory())

    data_factory = unreal.DataAssetFactory()
    data_factory.set_editor_property("data_asset_class", unreal.PTNSampleDataAsset)
    data_asset = get_or_create("DA_PropertyTypeNavigatorSample", unreal.PTNSampleDataAsset, data_factory)

    for blueprint in (action_bp, actor_bp):
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
        unreal.log(f"Compiled {blueprint.get_path_name()}")

    action_class = unreal.EditorAssetLibrary.load_blueprint_class(f"{ROOT}/BP_SampleAction_Custom")
    actor_class = unreal.EditorAssetLibrary.load_blueprint_class(f"{ROOT}/BP_SampleActor")
    if not action_class or not actor_class:
        raise RuntimeError("Could not load the compiled Blueprint classes")

    data_asset.fill_with_sample_values(action_class, actor_class, user_struct)
    unreal.log(f"Filled {data_asset.get_path_name()}")

    for asset in (action_bp, actor_bp, user_struct, data_asset):
        path = asset.get_path_name()
        if not unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False):
            raise RuntimeError(f"Could not save {path}")
        unreal.log(f"Saved {path}")


try:
    main()
except Exception as exc:
    unreal.log_error(f"Property Type Navigator sample asset creation failed: {exc}")
    raise
