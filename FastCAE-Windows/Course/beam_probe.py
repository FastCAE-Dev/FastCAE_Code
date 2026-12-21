"""Independent feasibility check for a simply supported shelf crossbeam.
Run with Python 3.12 x64 and openseespywin. Units: N, mm, MPa. Positive load is downward.
This is a solver probe. No FastCAE menu or postprocessor is implemented by this file.
"""
from pathlib import Path
import math, json, sys
root = Path(__file__).resolve().parent
sys.path.insert(0,str(root/'solver'))
import openseespywin as ops

def solve(L, b, h, E, P, n=20):
    if any(not math.isfinite(x) or x <= 0 for x in (L,b,h,E,P)):
        raise ValueError('All dimensions, E and load must be positive finite numbers.')
    if n < 2 or n%2: raise ValueError('Use an even number of elements.')
    A=b*h
    I=b*h**3/12
    ops.wipe()
    ops.model('basic','-ndm',2,'-ndf',3)
    for i in range(n+1): ops.node(i+1,i*L/n,0.)
    ops.fix(1,1,1,0)
    ops.fix(n+1,0,1,0)
    ops.geomTransf('Linear',1)
    for i in range(n):ops.element('elasticBeamColumn',i+1,i+1,i+2,A,E,I,1)
    ops.timeSeries('Linear',1)
    ops.pattern('Plain',1,1)
    ops.load(n//2+1,0.,-P,0.)
    ops.system('BandGeneral')
    ops.numberer('Plain')
    ops.constraints('Plain')
    ops.integrator('LoadControl',1.)
    ops.algorithm('Linear')
    ops.analysis('Static')
    if ops.analyze(1)!=0:raise RuntimeError('OpenSees failed')
    ops.reactions()
    u=-ops.nodeDisp(n//2+1,2)
    M=max(abs(ops.eleForce(i,j)) for i in range(1,n+1) for j in (3,6))
    stress=M*h/(2*I)
    ref=P*L**3/(48*E*I)
    forces=[ops.nodeReaction(i,2) for i in (1,n+1)]
    assert math.isclose(u,ref,rel_tol=1e-7)
    assert math.isclose(M,P*L/4,rel_tol=1e-7)
    assert all(math.isclose(R,P/2,rel_tol=1e-7) for R in forces)
    return dict(load_N=P,deflection_mm=u,theory_mm=ref,relative_error=abs(u-ref)/ref,
                reaction_N=forces,moment_Nmm=M,stress_MPa=stress)
if __name__=='__main__':
    inputs=dict(L=1200.,b=30.,h=50.,E=200000.)
    data=dict(OpenSees=ops.version(),inputs=inputs,results=[solve(**inputs,P=p) for p in (500.,1000.,1500.)])
    print(json.dumps(data,indent=2))
    (root/'solver-check.json').write_text(json.dumps(data,indent=2),encoding='utf-8')
    sections = []
    for height in (50, 55, 60, 65):
        rows = [solve(**dict(inputs, h=height), P=p) for p in (500., 1000., 1500.)]
        peak = max(row['deflection_mm'] for row in rows)
        sections.append(dict(h_mm=height, b_mm=30, peak_mm=peak,
                             within_limit=peak <= 0.6, results=rows))
        print(f"30 x {height} mm   peak = {peak:.6f} mm   {'OK' if peak <= 0.6 else 'OVER'}")
    assert [s['h_mm'] for s in sections if s['within_limit']] == [60, 65]
    comparison = dict(context='Independent OpenSeesPy feasibility check, outside FastCAE',
                      OpenSees=ops.version(), L_mm=1200, E_MPa=200000, limit_mm=0.6,
                      sections=sections)
    (root/'section-check.json').write_text(json.dumps(comparison,indent=2),encoding='utf-8')
    ops.wipe()

