import json, os, sys
src = os.path.dirname(os.path.abspath(__file__))
here = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.getcwd()   # work dir: anchors.txt, v_*.png, output
A = {}
for line in open(os.path.join(here, 'anchors.txt'), encoding='utf-8'):
    v, js = line.split(' ', 1); A[v] = json.loads(js)
A['stand']['belt'] = [520, 515, True]; A['schematic']['port5'] = [648, 292, True]; A['schematic']['port3'] = [826, 296, True]
FOOT = 'ENG-001-D5 concept · blocking geometry, not final art · bore, stroke, rod, firing order, cam events from data/; block, head, intake, turbo shapes ESTIMATED'
D = {
 'in_car': dict(title='1 · Engine in the car (hood open)', sub='RB26DETT blocking in the BNR34 bay, longitudinal, cylinder 1 at the front; same orbit camera as the approved layout', callouts=[
   dict(a='plenum', x=520, y=240, t='Intake plenum + six throttle bodies', s='layout ESTIMATED', s2='overlay: engine.p_manifold, engine.mdot_air'),
   dict(a='cam_cover', x=560, y=150, t='Twin-cam head, 4 valves per cylinder', s='cam covers are decoration'),
   dict(a='belt', x=1230, y=700, t='Timing-belt end = cylinder 1 (front)', s='crank pulley turns with engine.theta'),
   dict(a='turbo_front', x=1230, y=250, t='Cam pulleys turn at θ/2 (belt drive)', s='twin turbos are behind, on the far (exhaust) side', s2='see view 2'),
 ]),
 'stand': dict(title='2 · Engine on a stand (exhaust side)', sub='Realistic-neutral materials; the stand is decoration and is not part of the simulation', callouts=[
   dict(a='cam_cover', x=1250, y=150, t='Head and cam covers', s='castings ESTIMATED'),
   dict(a='turbo_front', x=330, y=640, t='Front turbo, fed by cylinders 1–3', s='compressor wheel spin: engine.turbo_speed[front]', tag='ILLUSTRATIVE'),
   dict(a='turbo_rear', x=1250, y=330, t='Rear turbo, fed by cylinders 4–6', s='engine.turbo_speed[rear]', s2='180,000 rpm = full scale', tag='ILLUSTRATIVE'),
   dict(a='exh_manifold', x=330, y=150, t='Two 3-into-1 exhaust manifolds', s='routing ESTIMATED'),
   dict(a='belt', x=330, y=480, t='Timing-belt end = cylinder 1 (front)'),
   dict(a='stand', x=1290, y=760, t='Engine stand (decoration)'),
 ]),
 'cutaway': dict(title='3 · Cutaway through the bore axes, θ = 700° (cylinder 1 at spark)', sub='Near half of block, head and covers removed; intake side not drawn so all six bores are visible', callouts=[
   dict(a='spark1', x=1190, y=200, t='Spark, cylinder 1 at 700°', s='events.* kind spark:', s2='flash at its exact angle'),
   dict(a='cam_in', x=1190, y=120, t='Cams turn at θ/2; lift by the sin² law', s='intake: IVO 357°, 240°, 8.58 mm', s2='exhaust: EVO 121°, 236°, 8.28 mm'),
   dict(a='rod3', x=420, y=150, t='Pistons and rods: exact slider-crank', s='driven by engine.theta', s2='r 36.85 mm, l 121.5 mm, bore 86.0 mm'),
   dict(a='crank', x=330, y=720, t='Crank throws paired 1&6, 2&5, 3&4', s='firing order 1-5-3-6-2-4, 120° apart'),
   dict(a='belt', x=1190, y=640, t='Front: cylinder 1 (right)', s='cylinder 6 at the flywheel (left)'),
 ]),
 'schematic': dict(title='4 · Schematic materials, same cut and angle (θ = 700°)', sub='Colour codes data, not metal: intake teal, exhaust copper, moving parts slate, castings ghosted', callouts=[
   dict(a='port3', x=420, y=130, t='Intake port colour = engine.p_manifold', s='viridis, 20–220 kPa abs', s2='here 169.5 kPa abs (4,400 rpm WOT)'),
   dict(a='port5', x=420, y=215, t='Flow particles only while the intake valve is open', s='cylinders 3 and 5 here', s2='particle rate ∝ engine.mdot_air'),
   dict(a='spark1', x=1190, y=200, t='Spark flash, cylinder 1 at 700°', s='events.* kind spark'),
   dict(a='valve_ex', x=420, y=720, t='Exhaust valves copper, intake valves teal', s='lift from θ/2: cyl 2 exhaust 7.76 mm,', s2='cyl 3 intake 8.16 mm'),
   dict(a='turbo_front', x=1190, y=640, t='Turbos behind the section', s='spin from engine.turbo_speed', tag='ILLUSTRATIVE'),
 ]),
}
for v in D: D[v]['anchors'] = A[v]; D[v]['foot'] = FOOT
html = open(os.path.join(src, 'overlay.html'), encoding='utf-8').read().replace('__DATA__', json.dumps(D, ensure_ascii=False))
open(os.path.join(here, 'overlay_built.html'), 'w', encoding='utf-8', newline='\n').write(html)
print('BUILT', len(html))
