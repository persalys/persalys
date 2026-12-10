#!/usr/bin/env python

import os
import tempfile
from contextlib import contextmanager
from pathlib import Path

import openturns as ot
import openturns.testing as ott
import persalys


@contextmanager
def working_directory(path):
    previous = Path.cwd()
    os.chdir(path)
    try:
        yield
    finally:
        os.chdir(previous)


def create_legacy_study(cache_input, cache_output):
    study_file = Path("legacy_study.xml")
    placeholder = Path("migration_placeholder.csv")

    Path("input_template.txt").write_text("x=@x\n", encoding="utf-8")
    input_file = persalys.CouplingInputFile("input_template.txt")
    input_file.setConfiguredPath("input.txt")
    input_file.setVariables(["x"], ["@x"], [""])
    output_file = persalys.CouplingOutputFile("output.txt")
    output_file.setVariables(["y"], ["y="], [0], [0], [0])
    step = persalys.CouplingStep("", [input_file], [], [output_file])

    study = persalys.Study("legacy")
    model = persalys.CouplingPhysicalModel("legacyModel", [step])
    model.setCacheFile(str(placeholder))
    study.add(model)
    study.save(str(study_file))

    content = study_file.read_text(encoding="utf-8")
    content = content.replace(
        f'cacheFile_="{placeholder}"',
        f'cacheInputFile_="{cache_input}" cacheOutputFile_="{cache_output}"',
    )
    study_file.write_text(content, encoding="utf-8")
    return study_file


def check_valid_migration():
    input_file = Path("legacy_input.csv")
    output_file = Path("legacy_output.csv")
    input_file.write_text("x\n1\n2\n", encoding="utf-8")
    output_file.write_text("y\n10\n20\n", encoding="utf-8")
    input_before = input_file.read_bytes()
    output_before = output_file.read_bytes()

    # An existing merged file must not be overwritten
    existing_merged = Path("legacy_input_merged.csv")
    existing_merged.write_text("preserve me\n", encoding="utf-8")

    study_file = create_legacy_study(input_file, output_file)
    study = persalys.Study.Open(str(study_file))
    model = study.getPhysicalModels()[0].getImplementation()

    merged_file = Path("legacy_input_merged_1.csv")
    assert model.getCacheFile() == str(merged_file), model.getCacheFile()
    assert input_file.read_bytes() == input_before
    assert output_file.read_bytes() == output_before
    assert existing_merged.read_text(encoding="utf-8") == "preserve me\n"

    cache = ot.Sample.ImportFromTextFile(str(merged_file), ";")
    assert cache.getSize() == 2
    assert cache.getDimension() == 2
    assert list(cache.getDescription()) == ["x", "y"]
    ott.assert_almost_equal(cache, [[1.0, 10.0], [2.0, 20.0]])

    migrated_file = Path("migrated_study.xml")
    study.save(str(migrated_file))
    reloaded_study = persalys.Study.Open(str(migrated_file))
    reloaded_model = reloaded_study.getPhysicalModels()[0].getImplementation()
    assert reloaded_model.getCacheFile() == str(merged_file)
    assert "cacheInputFile_" not in migrated_file.read_text(encoding="utf-8")
    assert "cacheOutputFile_" not in migrated_file.read_text(encoding="utf-8")


def check_missing_legacy_file_is_recreated():
    input_file = Path("missing_input.csv")
    output_file = Path("missing_output.csv")
    input_file.write_text("x\n1\n", encoding="utf-8")

    study_file = create_legacy_study(input_file, output_file)
    study = persalys.Study.Open(str(study_file))
    model = study.getPhysicalModels()[0].getImplementation()

    merged_file = Path("missing_input_merged.csv")
    assert model.getCacheFile() == str(merged_file)
    cache = ot.Sample.ImportFromTextFile(str(merged_file), ";")
    assert cache.getSize() == 0
    assert cache.getDimension() == 2
    assert list(cache.getDescription()) == ["x", "y"]


def check_invalid_legacy_files():
    input_file = Path("invalid_input.csv")
    output_file = Path("invalid_output.csv")
    input_file.write_text("x\n1\n2\n", encoding="utf-8")
    output_file.write_text("y\n10\n", encoding="utf-8")

    study_file = create_legacy_study(input_file, output_file)
    try:
        persalys.Study.Open(str(study_file))
    except RuntimeError:
        pass
    else:
        raise RuntimeError(
            "Legacy cache files with different sizes were accepted"
        )


if __name__ == "__main__":
    original_directory = Path.cwd()
    with tempfile.TemporaryDirectory() as directory:
        try:
            valid_directory = Path(directory) / "valid"
            valid_directory.mkdir()
            with working_directory(valid_directory):
                check_valid_migration()

            missing_directory = Path(directory) / "missing"
            missing_directory.mkdir()
            with working_directory(missing_directory):
                check_missing_legacy_file_is_recreated()

            invalid_directory = Path(directory) / "invalid"
            invalid_directory.mkdir()
            with working_directory(invalid_directory):
                check_invalid_legacy_files()
        finally:
            os.chdir(original_directory)
