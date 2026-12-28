#!/usr/bin/env python3
"""Weld coincident vertices after OpenSCAD 2021.01 binary export.

Use within mechanical/v04, e.g. python tests/clean_stl.py STL/carrier.stl
Run check_v04.py afterwards. This only removes rounding artifacts; it does
not fill holes or infer missing geometry. Requires Python VTK.
"""
import argparse
from pathlib import Path
import vtk


def weld(path):
    reader = vtk.vtkSTLReader()
    reader.SetFileName(str(path))
    cleaner = vtk.vtkCleanPolyData()
    cleaner.SetInputConnection(reader.GetOutputPort())
    cleaner.ToleranceIsAbsoluteOn()
    cleaner.SetAbsoluteTolerance(0.00001)
    cleaner.ConvertPolysToLinesOff()
    cleaner.ConvertLinesToPointsOff()
    cleaner.Update()
    if not cleaner.GetOutput().GetNumberOfPolys():
        raise ValueError(f"No solid mesh in {path}")
    target = path.with_suffix(".tmp")
    writer = vtk.vtkSTLWriter()
    writer.SetInputConnection(cleaner.GetOutputPort())
    writer.SetFileName(str(target))
    writer.SetFileTypeToBinary()
    if not writer.Write() or writer.GetErrorCode():
        raise RuntimeError(f"STL write failed for {path}")
    target.replace(path)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+", type=Path)
    args = parser.parse_args()
    for file in args.files:
        if file.suffix.lower() != ".stl" or not file.is_file():
            raise ValueError(file)
        weld(file)
