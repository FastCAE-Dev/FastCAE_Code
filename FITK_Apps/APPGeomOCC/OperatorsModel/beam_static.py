"""Simply supported 2-D elastic beam. JSON input and output use N, mm and MPa."""
import json
import math
import sys

if __name__ == "__main__" and len(sys.argv) > 1:
    sys.path.insert(0, sys.argv[1])

if sys.platform == "win32":
    import openseespywin as ops
else:
    import openseespy.opensees as ops


def element_peak(start, end, first, last):
    length = end - start
    disp0, slope0 = first
    disp1, slope1 = last
    linear = length * slope0
    quadratic = 3 * (disp1 - disp0) - length * (2 * slope0 + slope1)
    cubic = 2 * (disp0 - disp1) + length * (slope0 + slope1)
    if slope0 <= 0:
        return disp0, start
    if slope1 >= 0:
        return disp1, end
    low, high = 0., 1.
    for _ in range(55):
        mid = (low + high) / 2
        if linear + mid * (2 * quadratic + 3 * cubic * mid) > 0:
            low = mid
        else:
            high = mid
    mid = (low + high) / 2
    return disp0 + mid * (linear + mid * (quadratic + mid * cubic)), start + mid * length


def solve_case(span, width, height, modulus, limit, case):
    force, position, pair = case["force"], case["x"], case["pair"]
    if not all(math.isfinite(value) and value > 0 for value in
               (span, width, height, modulus, limit, force)):
        raise ValueError("Dimensions, modulus, limit and force must be positive and finite")
    if not 0 <= position <= (span / 2 if pair else span):
        raise ValueError("Load position outside the permitted interval")
    forces = {position: force}
    if pair and span - position != position:
        forces = {position: force / 2, span - position: force / 2}
    coords = sorted({0., span, *forces})
    inertia = width * height**3 / 12
    ops.wipe()
    ops.model("basic", "-ndm", 2, "-ndf", 3)
    for tag, coord in enumerate(coords, 1):
        ops.node(tag, coord, 0.)
    ops.fix(1, 1, 1, 0)
    ops.fix(len(coords), 0, 1, 0)
    ops.geomTransf("Linear", 1)
    for element in range(1, len(coords)):
        ops.element("elasticBeamColumn", element, element, element + 1,
                    width * height, modulus, inertia, 1)
    ops.timeSeries("Linear", 1)
    ops.pattern("Plain", 1, 1)
    for coord, load in forces.items():
        ops.load(coords.index(coord) + 1, 0., -load, 0.)
    ops.system("BandGeneral")
    ops.numberer("Plain")
    ops.constraints("Plain")
    ops.integrator("LoadControl", 1.)
    ops.algorithm("Linear")
    ops.analysis("Static")
    if ops.analyze(1) != 0:
        raise ArithmeticError("OpenSees static analysis failed")
    ops.reactions()
    left, right = (ops.nodeReaction(tag, 2) for tag in (1, len(coords)))
    if (not math.isclose(left + right, force, rel_tol=1e-7) or
            abs(right - sum(load * (coord / span) for coord, load in forces.items())) > 1e-7 * force):
        raise ArithmeticError("Support reactions failed the equilibrium check")
    nodal = [(-ops.nodeDisp(tag, 2), -ops.nodeDisp(tag, 3))
             for tag in range(1, len(coords) + 1)]
    peak, location = max(element_peak(coords[idx], coords[idx + 1], nodal[idx], nodal[idx + 1])
                         for idx in range(len(coords) - 1))
    moment = max(abs(ops.eleForce(tag, component))
                 for tag in range(1, len(coords)) for component in (3, 6))
    return dict(peak=peak, x=location if peak > 0 else None, left=left, right=right,
                stress=moment * height / (2 * inertia),
                passes=peak <= limit or math.isclose(peak, limit, rel_tol=1e-12))


def run(data):
    if not data["cases"]:
        raise ValueError("At least one load case is required")
    try:
        rows = [solve_case(data["span"], data["width"], data["height"], data["modulus"],
                           data["limit"], case) for case in data["cases"]]
        return dict(version=ops.version(), rows=rows)
    finally:
        ops.wipe()


if __name__ == "__main__":
    json.dump(run(json.load(sys.stdin)), sys.stdout, allow_nan=False)
