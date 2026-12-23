"""Long multiplayer stunt courses. Distances are metres, angles are degrees."""


def races(event, part, obj):
    def piece(kind, length, paint, width=24, *, angle=0, bank=0, car=None, props=(), **style):
        block = part(kind, length, angle, bank, width, car)
        block.update(neon=paint, **style)
        if props:
            block['objects'] = list(props)
        return block

    def turn(angle, length, paint, tilt=44):
        return piece('Curve', length, paint, angle=angle,
                     bank=tilt if angle > 0 else -tilt, rails='High walls')

    def service(length, paint, car=None):
        # Pick a repair pad on the left or fill boost on the right.
        return piece('Straight', length, paint, car=car, props=[
            obj('Arch', .12, color=paint), obj('Beacon', .3, -12.5, 'Lime'),
            obj('Beacon', .3, 12.5, 'Ice'), obj('Repair', .59, -4.3, 'Lime', scale=1.9),
            obj('Refill', .59, 4.3, 'Ice', scale=1.9)])

    def gap(length, paint):
        return piece('Jump', length, paint, 26, props=[
            obj('Flags', .2, -13.4, paint), obj('Flags', .2, 13.4, paint),
            obj('Hoop', .39, color=paint, scale=1.5), obj('Arch', .85, color=paint)])

    def boost(paint):
        return piece('Boost', 60, paint)

    def wire(length, width, paint):
        return piece('Beam', length, paint, width, props=[
            obj('Beacon', t, side*(width/2+.55), paint)
            for t in (.04, .48, .96) for side in (-1, 1)])

    def switch(length, paint, car, trap, offset=0):
        return piece('Straight', length, paint, car=car, props=[
            obj('Arch', .12, color=paint), obj('Flags', .48, -12.5, 'Ember'),
            obj('Flags', .48, 12.5, 'Ember'),
            obj(trap, .68, offset, 'Ember', scale=.86, rate=.88)])

    def slalom(hand, paint):
        return [turn(hand * step, abs(step)*6, paint, 36) for step in (46, -92, 46)]

    def loop(paint):
        # Each vertical loop shifts the centreline sideways by a deck width.
        # Opposing runs match the dimensions so that the offsets cancel.
        return piece('Loop', 410, paint)

    def run(name, vehicle, description, origin, laps, minutes, parts):
        # Closed geometry is also checked by FBlueprintTrack::Build at load time.
        assert sum(q['angle'] for q in parts if q['type'] == 'Curve') in (360, -360)
        assert len(parts) <= 200 and sum(len(q.get('objects', [])) for q in parts) <= 256
        cars = [q['vehicle'] for q in parts if 'vehicle' in q]
        assert not cars or cars[-1] == vehicle
        event(name, 2 if cars else 1, vehicle, description, origin=origin,
              parts=parts, closed=True, laps=laps, minutes=minutes, version=2)

    sea, rose = 'Aqua', 'Cherry'
    run('Sideways Skyline', 'apex',
        'Hold the wall above the bay. Straighten up before each gap. Green repairs on the left, blue boost on the right.',
        [8740, -820, 355], 5, 14, [
            service(300, sea), boost(sea), piece('Wall', 760, sea, 20),
            piece('Tube', 430, sea), loop(sea), boost(sea), gap(460, sea),
            piece('Straight', 180, sea), turn(90, 440, sea),
            piece('Roll', 590, rose), piece('Pipe', 470, rose), turn(90, 440, rose),
            service(300, rose), boost(rose), gap(460, rose),
            piece('Tunnel', 430, rose), boost(rose), loop(rose),
            piece('Wall', 760, rose, 18, rails='Left only'),
            piece('Straight', 180, rose), turn(90, 440, rose),
            piece('Tube', 470, sea), piece('Roll', 590, sea), turn(90, 440, sea)])

    ice, gold = 'Ice', 'Gold'
    run('Pinball Exchange', 'arrow',
        'Swap between a bike, buggy, kart and formula car. Pick a route past the rotating arms and swing wide at the hairpins.',
        [-2210, 860, 465], 4, 15, [
            service(330, ice), boost(ice), piece('Roll', 520, ice),
            switch(320, gold, 'talon', 'Pendulum', -3.8), piece('Wall', 670, gold),
            piece('Slalom', 380, gold), *slalom(-1, gold),
            service(300, ice, 'firefly'), boost(ice), gap(530, ice),
            piece('Tube', 420, ice), turn(-180, 920, ice, 54),
            piece('Tunnel', 330, gold), boost(gold), gap(530, gold),
            switch(320, gold, 'swerve', 'Rotor'), piece('Pipe', 520, gold),
            piece('Wall', 670, gold), *slalom(-1, gold),
            service(300, ice, 'arrow'), piece('Sweeper', 380, ice),
            boost(ice), piece('Roll', 420, ice), turn(-180, 920, ice, 54)])

    violet, lime = 'Purple', 'Lime'
    run('High Wire', 'volt',
        'Eight metres of open road over the sea. Line up before each narrowing, then ride the wall with one rail.',
        [2800, 1120, 425], 5, 16, [
            service(340, violet), wire(245, 12, violet), boost(violet),
            piece('Climb', 550, violet, angle=21), piece('Wall', 650, violet, 16, rails='Left only'),
            wire(310, 10, violet), piece('Dive', 550, violet, angle=21),
            piece('Tunnel', 320, violet), turn(90, 460, violet),
            piece('Drop', 325, lime), boost(lime), gap(365, lime),
            piece('Pipe', 260, lime), turn(90, 460, lime),
            service(340, lime), boost(lime), piece('Roll', 650, lime, 18),
            piece('Dive', 550, lime, angle=21), wire(310, 8, lime),
            piece('Climb', 550, lime, angle=21), wire(245, 10, lime),
            piece('Gantry', 320, lime), turn(90, 460, lime),
            piece('Wall', 325, violet, 18), boost(violet), gap(365, violet),
            piece('Straight', 260, violet), turn(90, 460, violet)])

    fire, pale = 'Ember', 'White'
    run('Blackout Circuit', 'comet',
        'Two loops, four gaps and four vehicle changes each lap. Stay central on the open walls. Time the final windmill.',
        [-2440, -2070, 520], 6, 27, [
            service(340, fire), boost(fire), gap(670, fire), piece('Tube', 400, fire),
            loop(fire), piece('Wall', 690, fire, 18, rails='Open'), *slalom(1, fire),
            switch(350, pale, 'nomad', 'Pendulum', 4.2), piece('Barrier', 330, pale),
            turn(90, 510, pale), piece('Tunnel', 410, pale, rails='High walls'), boost(pale), gap(480, pale),
            service(290, fire, 'sumi'), piece('Roll', 520, fire), turn(90, 510, fire),
            piece('Tunnel', 340, pale), boost(pale), loop(pale),
            piece('Tube', 400, pale), *slalom(1, pale),
            service(350, fire, 'arrow'), piece('Wall', 690, fire, 18, rails='Open'),
            gap(670, fire), piece('Slalom', 330, fire), turn(90, 510, fire),
            switch(290, pale, 'comet', 'Rotor'), piece('Wall', 520, pale),
            boost(pale), gap(480, pale), piece('Windmill', 410, pale), turn(90, 510, pale)])
