# Changelog

[日本語](CHANGELOG.md) | English

The release workflow copies the section of the version being released into the GitHub release notes.

## 3.56.0 (2027-01-02)

- New spacecraft voyage "Lunokhod 1, the first rover on the Moon". Follow it on 17 November 1970 from the landing of Luna 17, down the ramps and about 20 m across the surface, to the opening of its lid with the solar cells inside
- The wheels turn with the ground and leave tracks on the Moon. The direction it drove off, how fast the ramps and lid move and the details of the lander are estimates. Its later drives over more than ten months are not drawn

## 3.55.3 (2027-01-02)

- Fixed your ship staying brightly lit inside the shade of hollows, cliffs and the night side on small bodies with real shapes, such as Phobos and Itokawa. Sunlight is now tested against the real shape instead of a sphere
- Spacecraft and landers near these bodies also go dark in the shade, and no longer cast a shadow on the ground while they are in it

## 3.55.2 (2027-01-02)

- Fixed the ground turning transparent when approaching hollows and slopes on small bodies with real shapes, such as Phobos and Deimos. Altitude and collision now use the very surface that is drawn
- Fixed nearby walls being cut away inside hollows and next to cliffs, where they are closer than the ground below
- On bodies with overhanging cliffs, touching the ground now moves you away from the nearest face instead of straight up
- Philae's shadow, which was missing in the final scene of its comet landing, now falls on the ground

## 3.55.1 (2027-01-02)

- The shading behind the display text is no longer a band across the whole width of the screen but a very faint blur around the text only, so the view stays open on wide screens
- Display text now has a thin outline, so it stays readable in front of a daytime sky or sunlit ground such as the Moon's or Mercury's
- The small globe at the top left no longer moves up and down with the number of text lines above it
- Fixed landers that had not been launched yet appearing, at earlier dates, as points of light circling Mars and other bodies. Landers are no longer drawn as points of light from afar
- Lander names are normally shown only within 5,000 km. Names of small moons such as Phobos take priority over those of artificial satellites
- While flying freely, the controller's A button now shows the detailed display while held (same as the `.` key) instead of toggling the autopilot. The autopilot is available with T on the keyboard or the on-screen button

## 3.55.0 (2027-01-01)

- Redesigned the on-screen display. The frames are gone: where you are is at the top left, the target at the top right, the date at the bottom left, the time to arrival at the bottom right, and speed and engine at the bottom center, leaving more of the view open
- Added a horizontal meter of bars rising to the right below the speed
- In the cockpit view (V), speed and altitude arcs surround the center
- Names are normally shown only for the target and a few of the bodies that look largest. Holding `.` shows all names, plus acceleration, pitch, roll and FPS
- Gave the voyages, the tour and the body information the same look
- Touch buttons are now round, and eight of them, such as the tour and the search, moved into a menu at the top right
- Fixed invisible buttons that could react to touches during a voyage

## 3.54.0 (2027-01-01)

- Added the launch of Sputnik 1, the first artificial satellite (4 October 1957), to the voyages: from its pad at Baikonur through the separation of the boosters and the release of the satellite into orbit. The orbit is computed to match the published one (the pitch during the climb, the separation speeds and the satellite's tumbling are estimates)
- Added Philae's comet landing (12 November 2014): it leaves Rosetta, falls for seven hours, bounces twice and comes to rest on its side. The path is computed from the comet's gravity and published figures (the first touchdown is placed at the target site, and the path and attitude during the bounces are estimates). The rotation of Comet Churyumov-Gerasimenko now follows the published changes of its period
- Added the return of Hayabusa2's sample capsule (5 December 2020), from its release through the glowing entry and the parachute to the landing in the Australian desert (the drag, the parachute's size and colors and the landing point are estimates, and there is no wind)
- Lightning now flashes in the clouds on Jupiter's night side. The rate and the trend with latitude follow Juno's observations (the place and time of each flash are estimates)

## 3.53.0 (2027-01-01)

- Added the first flight of the Mars helicopter Ingenuity (19 April 2021) to the voyages. Watch the first powered flight on another world from close to the ground and in real time, about two minutes from the rotors starting to turn through the hover about 3 m up and the turn on the spot to the landing. Times and places come from NASA's map data, and the height and turn follow a plot of the flight data (how the rotors spin up and down, the fine wobble and the details of the craft are estimates)
- After that, up to its 72nd flight in January 2024, Ingenuity stands at the landing place it occupied at that date. You can warp to it from the search, and the info screen shows its last landing and number of flights (the later flights themselves and the rotor damage of the last landing are not drawn)

## 3.52.0 (2027-01-01)

- Landed spacecraft and probes, the astronauts and equipment on the Moon, and your own ship at low altitude now cast shadows on the ground. They are computed from each craft's shape and the Sun's direction, follow the terrain, and blur with distance because of the Sun's size (how much skylight fills them is an estimate). There are none on Venus and Titan, where haze blocks direct sunlight, or over the sea
- Fixed the shadows of launch pads and rockets missing in the browser version

## 3.51.0 (2027-01-01)

- Added the first Space Shuttle flight (STS-1, Columbia) to the voyages. Follow it from liftoff on 12 April 1981 through the separation of the solid rockets and external tank, two days in orbit, atmospheric entry and the landing on the dry lake at Edwards Air Force Base. Entry to landing comes from the table NASA reconstructed from flight records, the orbit from published orbital elements, and the ascent is computed from published figures (the attitude during ascent and in orbit and the motion of released parts are estimates)
- Added Kennedy Space Center's pad 39A as it was in the Shuttle era, with the fixed service structure, the opened rotating service structure, the mobile launcher and the water tower. The arms swing away before liftoff (framework details and colours are estimates)
- Fixed the view snapping by more than 50° about 40 seconds after Vostok 1's liftoff
- Fixed the view showing empty air for about 20 seconds, and flipping twice, after Vostok 1's capsule lands

## 3.50.0 (2026-12-31)

- Engine flames are remade for your ship, Apollo, Artemis and the rockets that launch the probes. Instead of hard-edged cones they are soft, have depth, and spread as the air thins. Kerosene and solid propellant burn bright, hydrogen pale blue, and storable propellants are faint in vacuum (shape, brightness and length are estimates)
- Flames now grow at ignition and shrink away at shutdown, instead of vanishing in an instant at events such as stage separation (the times are estimates)
- The Vostok 1 capsule now chars gradually during entry, starting on the side facing the heat, instead of changing colour all at once. So do the Apollo, Orion and Venera 9 capsules (the times are estimates)
- Spirit's and Opportunity's airbags now take about a second to inflate (an estimate), and the backshell's braking rockets fire just before landing

## 3.49.0 (2026-12-31)

- Parachutes now stretch their lines and then fill, instead of being fully open in an instant (Apollo, Artemis, Vostok 1, the six Mars landers and Huygens)
  - Apollo's and Orion's open in reefed stages. Stage times and sizes come from NASA reports (Orion's reefed sizes and how fast the other craft's parachutes open are estimates)
  - On the Apollo, Artemis and Vostok 1 voyages the camera starts backing away before a parachute opens, and time runs at normal speed while it does
- Released parts now drift away instead of vanishing on the spot (how they fall is an estimate)
  - Drogue parachutes, the apex covers of the Apollo command module and Orion, heat shields, and backshells with their parachutes
  - The descent stages of Curiosity and Perseverance cut their bridles after touchdown and fly away
  - The Spirit and Opportunity landers are lowered on their 20 m bridles over about 10 seconds
  - Gagarin's parachute and the capsule's topple over at landing and collapse on the ground

## 3.48.3 (2026-12-31)

- Fixed dusk vanishing at sunset and turning straight into a starry sky, which happened on the ground near the equator and at altitude
- Fixed the picture jumping at scene changes on voyages
  - Apollo: the spacecraft vanished for a moment at docking in lunar orbit, the camera moved about 5 m as the service module separated, the picture shifted as the command module left the rocket, and the descent stage left behind suddenly went dark at liftoff from the Moon
  - Vostok 1: nobody was in the picture at the instant of Gagarin's ejection, and the capsule vanished
- Fixed the sky's brightness changing in a step when passing about 60 km altitude

## 3.48.2 (2026-12-30)

- Fixed the picture jumping at scene changes on the Venera 9 voyage
  - The spacecraft shifted for one frame as the lander separated, and the mother ship then vanished or went dark for a moment
  - The camera suddenly moved closer 8 seconds after separation
  - The parachutes appeared fully open in a single frame. Their lines now stretch out and they fill in about a second, while the braking parachute and the top half of the sphere drift away (the speeds are estimates). The camera pulls back beforehand so the canopies fit in the picture
- The globe minimap now also appears near Venus, showing the Magellan radar elevations in color (the colors are only a guide)

## 3.48.1 (2026-12-30)

- Near the ground on Venus and Titan, the haze now clears inside a sphere around your ship so that the terrain can be seen. The sphere's radius is three times your height (at least 1.5 km); the ground beyond it and the sky stay hazy. It works below 12 km (a viewing aid, not how it would really look)
- Fixed the rock field at the Venera 9 landing site looking like a dark round plate from above
- Retook four gallery pictures: the surfaces of Venus and Titan, Huygens descending, and Venera 9 on the ground

## 3.48.0 (2026-12-30)

- Added the voyage "Venera 9 (landing on Venus)". Follow the Soviet lander that sent the first pictures from the surface of another planet in October 1975: its separation from the mother ship, the entry at 10.7 km/s, the parachutes in the sulphuric acid clouds, the fall on nothing but a disc-shaped brake and the touchdown on a rocky slope. It starts a little over two days before Venus. The path is computed to fit the published times, angles, masses and landing point; the layout of the rocks, the colors of the ground and parachutes, the details of the craft and its swaying are estimates
- The mother ship and the lander can be chosen as targets and warped to, and the event list now includes the arrival at Venus and the landing
- The atmospheric entry glow now also appears on Venera 9 at Venus
- Added two pictures of Venera 9 to the gallery

## 3.47.0 (2026-12-30)

- Gagarin's first flight now begins on its launch pad at Baikonur. The rocket hangs in an opening of a platform built out over a 42 m deep flame trench, and at liftoff the four support arms open like petals. The voyage starts two minutes before liftoff. The opening, the service tower platforms and the height of the arms follow drawings of the Soyuz pad, and the trench outline follows OpenStreetMap; the 1961 details, the trench cross-section, the orientation of the platform, the colors, the ignition time and the speed of the arms are estimates
- Fixed the Vostok 1 capsule's attitude jumping about every 12 seconds during atmospheric entry, and once more 15 seconds after landing. The tumbling now dies away gradually in the air (the swinging motion is an estimate)
- Gagarin's first flight shows the time to launch before liftoff
- Retook the two pictures of Vostok 1 in the gallery

## 3.46.0 (2026-12-30)

- Added a voyage, "Gagarin's first flight": follow Vostok 1 on 12 April 1961 from liftoff at Baikonur, once around the Earth, through the ejection at 7 km, to the separate landings of the capsule and Gagarin, in 106 minutes and 13 scenes. The rocket, spacecraft, capsule, parachutes and Gagarin are 3D models based on published material. No trajectory data is public, so the path is computed to match the published heights, times, braking and landing site (the details of the ascent, the direction of the retrofire, the rotation of the craft, and the colors and opening of the parachutes are among the estimates; the launch pad is not drawn yet)
- Added Vostok 1 and its descent capsule as targets. The glow of atmospheric entry follows the shape of the spherical capsule
- Voyages shorter than a day show elapsed time in minutes and seconds and distance in km
- Added two pictures of Vostok 1 to the gallery

## 3.45.0 (2026-12-30)

- Added the air along the edge of the Earth as seen from space: a rim fading from white to blue by day, and a twilight band from orange to blue around sunset and sunrise. The light scattered by sunlit air and the sunlight lost to air and ozone are computed (the brightness of the band, the strength of multiply scattered light and the amount of aerosol are rough choices)
- Fixed the background staying bright grey after sunset at altitudes of 40-90 km, left over from 3.44.1
- Retook 8 gallery pictures and the approach to the Earth in the introduction video

## 3.44.1 (2026-12-29)

- Fixed the background turning a flat bright grey in space and on the Moon just after the Sun set behind the edge of the Earth or Moon, and just before it rose. The zodiacal light close to the Sun is hundreds of times brighter than the Milky Way and saturated on the shared scale. It is now dimmed as if eyes had adapted to its brightest part above the edge, leaving a soft glow on the side of the Sun. Views with the Sun more than 30° behind the edge (a rough choice) and the night sky from the ground are unchanged

## 3.44.0 (2026-12-29)

- Added noctilucent clouds: clouds of ice 83 km up that glow as blue-white streaks near the horizon on summer nights at high latitudes. From space they show just above the edge of the Earth soon after the Sun has set. Their season, latitudes and average brightness follow observations by the AIM satellite (the mean of 2008–2016). Where they are on a given day, their shapes, their drift, and their brightness on screen are estimates

## 3.43.0 (2026-12-29)

- The voyages of Voyager 1 and 2 now begin with their launches. The Titan IIIE-Centaur lifts off from Cape Canaveral's Launch Complex 41 as it was in 1977. The solid rockets, first stage, fairing, second stage, Centaur and propulsion module separate at the actual times, and Voyager unfolds its stowed booms at the end. Each voyage gains seven launch scenes.
- Altitudes and speeds during the climb are estimates computed from engine thrust and vehicle weight. Fine dimensions of the launch site and the inclination of Voyager 2's parking orbit are also estimates.

## 3.42.1 (2026-12-29)

- Browser version: fixed share links to low-lying places, such as Gale crater on Mars or the southern far side of the Moon, putting your ship several kilometres too high. The ship was pushed up by the provisional ground used until the terrain data arrives, and stayed there. Also fixed the linked position shifting by up to about 200 m when the finer elevation data arrives

## 3.42.0 (2026-12-29)

- The amount of dust in the Martian air now changes with the date and the place. From January 2006 to February 2021 it follows spacecraft observations combined with an atmosphere model (OpenMARS). In the global dust storms of July 2007 and June-July 2018 the markings almost vanish from space, and on the ground the sky turns a dark reddish brown. Other dates use the seasonal average of years without a global storm.
- Dust devils now appear near the ground on Mars around midday in spring and summer. Their number and diameters follow observations; the place, time and height of each one are estimates.

## 3.41.0 (2026-12-29)

- Inside Saturn's rings, or within a few hundred metres of them, the individual blocks of ice that make up the rings now appear. Until now the rings were only a flat sheet
  - The range of particle sizes (a few millimetres to about 11 m) and the mix of large and small follow observations for the C ring, B ring, Cassini Division and A ring, in a layer about 10 m thick. The A ring and part of the B ring also show streaks about 60 m apart (self-gravity wakes)
  - The positions and shapes of the particles and the layout of the streaks are estimates. The particles are drawn as if they circled Saturn together with your ship, those smaller than about 6 cm are drawn as haze, and the ship does not collide with them
  - Drawing is heavier inside the rings (about 0.1 s per frame at 1280×720 on integrated graphics). More than a few kilometres away nothing changes
- Fixed the near side of the rings of Saturn, Uranus and Neptune being cut away when the camera was within or right above the rings (Jupiter's rings are unchanged: they are brightened 100,000 times to be seen from afar, and in reality cannot be seen up close)

## 3.40.0 (2026-12-29)

- The dunes of Mars are redrawn with the direction and spacing measured from real images. Until now every dune field had the same stripes, 300 m apart and in the same directions
  - Direction and spacing were measured at about 5,700 places in a global satellite mosaic (CTX, NASA/JPL/MSSS/The Murray Lab), and the roughly 4,500 reliable ones are used. The long rows around the north pole and the widely spaced dunes on crater floors now look different from place to place
  - The dunes have sharp crests, with a gentle upwind side and a steep downwind side
  - Their height (6% of the spacing), which side is downwind and the position of each individual dune are estimates. Scattered crescent dunes are also drawn as connected rows, and where two sets of crests overlap the direction can differ from the main crests. The dunes are drawn by shading only, so they do not show in the outline of the horizon
- Rendering is hardly any slower (the differences on the PC tested are within measurement noise)
- Removed a description of the old Earth dunes, dropped in 3.39.0, that was still in the README

## 3.39.0 (2026-12-28)

- The dunes of Earth's deserts are redrawn from real data. Until now every desert had the same stripes in the same directions, placed by guessing from the colors of the map
  - Dunes appear where a worldwide classification made from satellite images (GSDP30) has them. Deserts that looked flat, such as the Simpson and Great Sandy Deserts, now have their rows of dunes, and the false stripes on plains without dunes are gone
  - Their direction, spacing and height follow about 55,000 measurements, one about every 11 km, from real elevations (Copernicus DEM, 90 m spacing)
  - The position of each individual dune and the small dunes riding on large ones are estimates. The dunes are drawn by shading only, so they do not show in the outline of the horizon. Dunes missing from the classification, such as small coastal ones, are not drawn
- The relief of the dunes is drawn once into images fixed to the ground and reused, so rendering is hardly any slower (at most about 2% on the PC tested)

## 3.38.4 (2026-12-28)

- For six spacecraft, the periods in which the JPL Horizons data was still a prediction or strayed from the real path now follow the reconstructed trajectories published by NAIF. The largest previous errors are in parentheses
  - Hayabusa2: December 2014 – June 2018 and November 2019 – August 2023 (about 890,000 km, January 2017)
  - Rosetta: February 2005 – December 2010 (about 14,000 km). Its closest approach to Mars in 2007, which came about 14 minutes early, is also corrected
  - Venus Express: November 2005 – April 2006 (about 10,000 km)
  - Cassini: March 2001 – May 2004 (about 6,300 km)
  - Deep Impact: December 2008 – February 2009 and October 2009 – March 2010 (about 1,700 km)
  - Galileo: January – November 2002 (about 650 km)
- The difference from the reconstructions is now about 50–260 km in orbit around the Sun and about one part in 100,000 of the distance near planets. Joins between reconstructions (up to about 660 km) are smoothed, so the path across them is an estimate

## 3.38.3 (2026-12-28)

- Stardust's path after its return to Earth in January 2006 now follows the final trajectory reconstructed by JPL's navigation team. Much of the JPL Horizons data there was still predictions and plans, up to about 256,000 km from the reconstruction (June 2010). The difference is now at most about 81 km in cruise and about 0.6 km close to Earth in the 2009 swingby
- Stardust's closest approach to Comet Tempel 1 (15 February 2011) is now 182 km instead of 203 km, close to the announced 181 km
- Stardust's trajectory now runs to 30 April 2011 and includes the final burn of 24 March that used up its propellant. After that it keeps orbiting the Sun on the orbit left by that burn (an estimate)

## 3.38.2 (2026-12-28)

- Stardust's return to Earth (January 2006) now follows the final trajectory reconstructed by JPL's navigation team; the JPL Horizons data used before was a prediction there. The largest difference from the reconstruction falls from about 38 km to about 6.6 km (near Earth, from about 7 km to about 0.5 km). The small thruster firings after the flyby are included
- Corrected OSIRIS-REx's path just after launch. The first 8 hours or so followed the pre-launch plan; they are now traced back by gravity from the orbit determined by tracking, cutting the largest difference from about 16 km to about 1.3 km

## 3.38.1 (2026-12-28)

- Corrected spacecraft paths close to planets. The trajectory points were 10 minutes apart, which put many spacecraft a few km to about 40 km off around closest approach. Passes of Earth, Venus, Mercury, Mars and other planets now use points every minute, bringing most spacecraft to within about 0.5 km of JPL Horizons
- Corrected Hayabusa2's Earth swingby of December 2015. For about 5 hours around closest approach the Horizons points stray up to about 680 km from the path gravity allows, so that stretch now follows gravity. The closest altitude becomes 3,089 km, matching JAXA's announcement (about 3,090 km)
- Corrected Europa Clipper's path just after launch, which was up to about 185 km off during the engine burn. A 50 km jump in the Horizons trajectory is spread over about 10 minutes (the path there is an estimate)

## 3.38.0 (2026-12-27)

- SLIM's voyage now begins with the launch of H-IIA flight 47 from Tanegashima's Pad 1, shown continuously until the X-ray observatory XRISM and then SLIM separate, with a two-storey fairing, a model of XRISM and nine captioned scenes. Event times are the measured (preliminary) values; altitudes and speeds are estimated from the plan for flight 30 (Hitomi), which flew to the same orbit
- The James Webb Space Telescope follows JPL's new prediction, now to 20 December 2031 (up to about 745 km from the previous version, only in the predicted part after December 2026)
- Fixed path errors just after launch: up to about 128 km in the James Webb Space Telescope's first hour and about 7 km for SLIM, both now about 0.5 km

## 3.37.0 (2026-12-27)

- The voyages of Chandrayaan-3 and Mangalyaan now begin with their launches. The LVM3 and PSLV rockets lift off from the Second and First Launch Pads of India's Satish Dhawan Space Centre at Sriharikota, drop their boosters, fairing and stages in turn, and release the spacecraft. Times, altitudes and speeds are planned values from ISRO's launch brochures; the fine path between them and the second of Mangalyaan's liftoff, among other details, are estimates
- Added captions for the launch scenes of both voyages (five for Chandrayaan-3, eight for Mangalyaan)

## 3.36.0 (2026-12-27)

- The voyages of Hayabusa2 (2014) and Akatsuki (2010) now begin with their launches from the Tanegashima Space Center. An H-IIA rises from Yoshinobu Launch Pad 1, and seven captioned scenes follow the booster, fairing and first stage separations, the parking orbit, the second stage's second burn and the spacecraft's separation
- Added the facilities of Yoshinobu Launch Pad 1, with its large service tower for Akatsuki in 2010
- Event times are the actual values from the launch reports; altitudes and speeds are planned values from the launch plans. The fine path between them, the pad's dimensions and details of the folded solar panels are among the estimates (listed in the README)
- The Sun's glare no longer shows through the rocket or the service tower near a launch pad

## 3.35.0 (2026-12-27)

- Launch scenes now take place at modelled launch sites: Kennedy Space Center pads 39A and 39B with the red tower and mobile launcher for the nine Apollo flights, today's pad 39B with its mobile launcher and lightning towers for Artemis I and II, and Yoshinobu Launch Pad 2 at Tanegashima for MMX. The main dimensions are published values; fine framework, piping, and the shape and place of buildings are estimates from photos and other references.
- A voyage now begins with the camera low beside the pad, looking up at the rocket and following it as it climbs. The tower arms swing away at liftoff.
- Smoke now bursts from the pad and the flame lights up the structures. The SLS and H3 leave a column of smoke from their solid boosters. At night, floodlights light the pad and the rocket. The spread of smoke and flame and the timing and speed of the arms are estimates.
- Rockets now stand on top of the launcher (the position is raised only just after liftoff and returns to the recorded path by 6 km altitude).
- The launch scene in the introduction video has been replaced with the new one, and a picture of the Apollo 11 launch has been added.

## 3.34.0 (2026-12-27)

- The polar caps of Mars now change with the seasons. Carbon dioxide frost spreads in winter, and only the permanent ice remains in summer. The size while shrinking comes from Mars Reconnaissance Orbiter images; the size while spreading, the ragged edge and the colour are estimates.
- Added the auroras of Jupiter and Saturn, bands of light around the poles on the night side. The shape of Jupiter's bands comes from Juno observations; the average brightness, Jupiter's colour and the unevenness are estimates.
- Apollo and Orion capsules that have splashed down now tilt and bob slightly with the waves (how they respond is an estimate).
- Fixed: the Earth's auroral band did not turn with the ground, so it looked equally close at every longitude. It now appears close from Canada, near the magnetic pole, and distant from Siberia.

## 3.33.1 (2026-12-27)

- Fixed the atmospheric entry speed of the spacecraft returning to Earth. Across the nine Apollo flights and Artemis I and II it ranged from 9.7 to 11.7 km/s; it now matches the recorded speed of about 11.0 km/s. The time, place and peak deceleration from entry to parachute opening now follow the records without stretching time (Artemis II peaks at about 4.6 g, above the 3.9 g reported in the news)
- Fixed where Apollo 8 entered the atmosphere. The longitude in the source table (179.89° W) appears to be a misprint, so the position given in another table of the mission report (176.89° E) is used. The return path moves by up to about 340 km
- Fixed Apollo 14's return path after its last course correction, which had become a different, faster orbit than recorded
- Fixed spacecraft speeds being off by up to about 0.4 km/s for about two minutes after reaching orbit at launch and before entry. The same offset near the Moon (up to about 0.1 km) is fixed too
- Fixed a sudden change in sideways speed at the moment the parachutes open

## 3.33.0 (2026-12-27)

- Added the glow of atmospheric entry. The Apollo and Orion command modules returning to Earth, the six Mars landers and Huygens at Titan are now wrapped in glowing gas with a wake streaming behind, and their heat shields turn red-hot. The strength comes from published heating formulas, using the speed of the trajectory and the air density. The colors, the shape and length of the wake and the conversion to visible brightness are estimates
- Added a picture of the Artemis II entry to the README

## 3.32.0 (2026-12-27)

- Swell and wind waves now move across the Earth's oceans when seen from below about 20 km. The speed of the waves, the spread of the Sun's glitter and the amount of whitecaps follow reality, the distant sea reflects the sky, and the waves are calmer near the shore. A 7 m/s wind and swell about 2 m high are assumed for every ocean, and the directions and arrangement of the waves are estimates
- The height of the sea surface does not change, so a capsule that has splashed down does not bob on the waves

## 3.31.0 (2026-12-27)

- Lightning now flashes inside the clouds on the Earth's night side as seen from space. How often each place flashes follows NASA satellite observations (the eastern Congo is the most active), the worldwide total follows published figures (from about 34 per second in February to about 58 in August), and the active regions shift with the month. Each flash lasts about half a second and flickers several times. The time and place of each individual flash are estimates
- Lightning is not drawn on the day side or below about 50 km altitude

## 3.30.0 (2026-12-26)

- Earth's sea ice now changes with the seasons. The ice of the Arctic, the Southern Ocean, the Sea of Okhotsk and so on grows and shrinks with the monthly extent measured by satellites (the 2016–2025 average of the NSIDC Sea Ice Index). It used to be the same all year, with hardly any ice in the Arctic Ocean
- From nearby, sea ice breaks up into floes and cracks with open water between them (their shapes are estimated). The small globe at the upper left shows the same ice

## 3.29.0 (2026-12-26)

- Total solar eclipses now show the red chromosphere and prominences on the edge of the Sun. The chromosphere glows as a thin arc on one side as totality begins and ends, and prominences that reach beyond the Moon's edge stay visible during totality (they are small, so zoom in to see their shapes). Their latitudes, heights and widths follow observed statistics, and their number follows the sunspot cycle. The place and shape of each one are estimates and do not match photographs of real eclipses
- The corona now lines up with the Sun's equator instead of the sides of the screen, and its shape follows the sunspot cycle (nearly round in years with many sunspots, longer along the equator in quiet years)
- Fixed the Moon sometimes looking as bright as a full moon in total eclipses with a low Sun or seen from high altitude
- Replaced the two pictures of total eclipses in the introduction

## 3.28.1 (2026-12-26)

- Fixed mountain ridges and crater rims that seemed to ripple while you flew at low altitude. The terrain mesh used to move with your ship; it is now fixed to the ground (on Earth, the Moon, Mars and every other body with relief). Distant ridges are also more accurate. Drawing is slightly heavier at low altitude over mountains
- Reshot the Earth scene of the introduction video (no more rippling ridges, and no frames where your ship changes shape for an instant). The picture of the Apollo 15 landing now shows the current ground as well

## 3.28.0 (2026-12-25)

- Added volumetric clouds at low altitude on Earth. You can fly above, through and below them; they cast shadows on land and sea and hide the Sun. Where clouds are common comes from NASA's cloud image, while the shape and height of each cloud are estimates (they are not the actual weather of the day and do not drift with the wind)
- Added a setting for the volumetric clouds (F10). They are on by default in the desktop version and off by default in the browser version. They are not drawn during spacecraft and Apollo voyages, and the sky is kept clear around the place when you go to the ground to watch an eclipse, a supernova or the night sky of a city
- Replaced the introduction video and three pictures with ones that show the clouds

## 3.27.0 (2026-12-25)

- The ground on Earth, which looked like a flat single color from low altitude, now has patterns: city blocks, streets and buildings where the night lights are strong, field plots on the flat land of inhabited regions, and mottling in forests and grassland (the layout is an estimate and does not match the real places; colors seen from afar are unchanged)

## 3.26.0 (2026-12-25)

- Neptune and Uranus are closer to their true colors. Neptune changes from the deep blue of enhanced images to a pale blue, with sparse, thin white clouds, and its Great Dark Spot appears faintly only around 1989
- Rebuilt the surfaces of the Sun and stars: rounder granules, and sunspots with an irregular umbra ringed by a filamentary penumbra. Small spots line up beside the spots on the Sun
- Softened the camouflage-like edges of the dark sand on Mars and stretched it downwind

## 3.25.2 (2026-12-25)

- Fixed the Apollo command module drifting to the edge of the view, sometimes behind the orbit map, after the service module is jettisoned (on Apollo 13 the departing service module is easier to see too)

## 3.25.1 (2026-12-25)

- Fixed the service module turning into the Voyager probe when it was jettisoned on the way back to Earth on Apollo 15 to 17
- Fixed fine ground relief going missing on worlds without polar elevation data, and in the browser version before that data arrives (in some places the camera ended up below the ground and the ground vanished)

## 3.25.0 (2026-12-24)

- Added the Apollo astronauts on the lunar surface, in the seven scenes where photos show where and how they stood (Apollo 11's flag and seismometer, and beside the flags of Apollo 12, 14, 15, 16 and 17). The camera comes down close to the photographer
- The US flags now appear when they were actually raised and face the way the photos show. Corrected the position of Apollo 16's flag, and added the rovers parked near the flags of Apollo 15 to 17
- Fixed small craters breaking up into blocks when seen from very close to the ground
- Around the Apollo landing sites the larger procedural craters and boulders are no longer shaded, to match the photos

## 3.24.0 (2026-12-24)

- Rebuilt your ship with a new shape (a fictional craft about 23 m long, with a big center nozzle and two side engine blocks held on arms)
- Switching engines now changes the ship's shape and where it fires from in about a second (1–3: small nozzles, 4–5: the side blocks, 6: the big center nozzle, 7–8: glowing rings)
- Retook the README pictures that show your ship, and the video

## 3.23.0 (2026-12-24)

- Rebuilt the Saturn V in fine detail, with heights from Boeing's 1967 drawing and paint from Apollo 11 photos (the shapes of small parts and the position and number of the letterings are rough; every mission uses Apollo 11's paint)
- Corrected the Saturn V's height, which was about 15 m too tall, to 110.6 m, and matched the stage separations and the lunar module extraction to it
- Rebuilt the H3 rocket that launches MMX in fine detail from JAXA's illustrations (the angles of the solid boosters, the fairing lettering and the details inside the second stage are rough)
- Corrected the H3's colors, the boundary between its first and second stages (the interstage stays with the first stage), the height of the second-stage engine nozzle, and the spacing of the solid boosters

## 3.22.0 (2026-12-24)

- Rebuilt the Artemis program's Orion spacecraft, SLS rocket and parachutes in fine detail, from the dimensions in the SLS and Orion Reference Guides and NASA photos (the positions of the windows and hatch, and the layout of small parts and markings, are rough)
- Added the solar arrays folded against the body, the crew module charred by reentry, and the uprighting balloons after splashdown (the times when charring starts and the balloons open are rough)
- Corrected the color of the stage adapter (white to orange), the bottom of the solid rocket boosters, which reached about 1 m below the ground, and the position of the launch abort tower's nozzles
- In normal flight Orion now keeps its tail to the Sun to light its solar arrays, as it really does (the time taken to turn is rough)
- Retook the four README pictures of the Artemis program

## 3.21.0 (2026-12-24)

- Added the US flags and instruments (seismometer, laser reflector, central station and power source) at the landing sites of Apollo 11, 12 and 14 to 17, and the lunar rovers of Apollo 15 to 17 where they were finally parked. They appear when the moonwalk that placed them ends and stay after liftoff. The positions of the landers, central stations, seismometers and rovers are published measurements from orbiter images (the bearings of the flags other than Apollo 15's and 17's, the exact spots of power sources and reflectors, and headings are rough)
- Apollo 11's flag is blown over at liftoff, and Apollo 12's hangs limp because the latch of its crossbar broke
- While the command and service module orbits the Moon alone, Apollo 15 and 16 extend two instrument booms and Apollo 17 extends antennas reaching 10.4 m to each side (times and directions are rough)
- An umbilical now joins the astronaut to the craft during the spacewalks on the way back to Earth (its path is rough)
- Retook the README picture of Apollo 15's spacewalk

## 3.20.0 (2026-12-24)

- Rebuilt the scientific instrument bay of the Apollo 15 to 17 service modules from the layout drawing in NASA's press kit and photographs. Once the door is jettisoned, the cameras and spectrometers can be seen inside an open bay. Apollo 17 has different instruments from 15 and 16, and on 15 and 16 the subsatellite's box is empty after the release (the sizes and exact arrangement of the instruments are rough)
- The subsatellite, the bay door, the spacewalk suits and the command module's hatch are rebuilt in finer detail too. On Apollo 16 and 17 the astronaut outside has a red stripe on the helmet, as photographed
- The astronaut working at the bay no longer floats outside the craft but stands in the foot restraint inside
- The service module's main engine nozzle is now copper and grey, its aft end is covered in silver insulation, and the antennas on its sides are half discs
- Retook two README pictures of Apollo 15

## 3.19.0 (2026-12-24)

- Rebuilt the Apollo command and service module, lunar module and parachutes in much finer detail, using the dimensions in NASA's press kit and reports, a study guide to the lunar module's structure and photographs from the flights (the shapes and positions of small parts, the tilt of the open parachutes and the charring are rough)
- Service module: the body, about 3 m too long, now has its published length, and the attitude thrusters, 45° out of place, are where they belong
- Command module: the hatch moved from directly above the instrument bay to 38° beside it, and the spacewalks follow. The surface is charred after entry, and the apex cover is dropped before the parachutes come out
- Lunar module: the docking port, which sat too low, is at its real height; the legs point fore, aft, left and right, with the ladder on the front leg. The way the legs fold for launch is corrected too
- Apollo 13's lunar module is now jettisoned with its legs extended, as photographed (the time they were extended is an estimate)
- Fixed an extra sphere of about 2 m radius drawn at the position of Apollo and Artemis craft, which were also treated as bodies able to hide the Sun
- Retook the four README pictures of Apollo 15

## 3.18.0 (2026-12-24)

- Rebuilt Spirit, Opportunity, Phoenix and InSight in much finer detail, from entry capsule to landed craft, using the dimensions in NASA's press kits, NAIF's frame definitions, assembly and test photographs and the landers' own pictures from Mars (the airbag size, the open parachute sizes and the shapes and positions of small parts are rough)
- Phoenix and InSight used to share their descent shapes; each now has its own
- Spirit and Opportunity turned into bare rovers 10 minutes after landing; they now sit on their opened landers until the day they really drove off (11 and 6 days later). The bridle holding the lander is cut 3 seconds before first impact
- Phoenix and InSight had their solar arrays open from the moment of touchdown; the arrays now open 20 minutes later. From 12 February 2019 InSight has its seismometer, shield and heat probe on the ground
- Retook the README picture of the airbags

## 3.17.0 (2026-12-24)

- Rebuilt Curiosity and Perseverance in much finer detail, from entry capsule and parachute to descent stage and rover, using the dimensions in NASA's press kits, NAIF's frame definitions, assembly photographs and design drawings. The two rovers used to share one shape; they now differ in their wheel treads, arm tools, cameras and deck instruments (the shapes and positions of small parts are rough)
- Perseverance's parachute now carries the binary pattern that spells "DARE MIGHTY THINGS" and JPL's coordinates, as in NASA's decoder diagram (the arrangement of colors on Curiosity's parachute is rough)
- Rover camera masts: they were already up during the descent; they now land folded down and go up two days later. The wheels start folded and open as the lowering ends (the folded shapes and the time the mast goes up are rough)
- Retook the README picture of the sky crane

## 3.16.0 (2026-12-23)

- Rebuilt Chandrayaan-3 (lander and propulsion module), SLIM, the Galileo entry probe and Huygens in much finer detail from ISRO's multi-view drawings, JAXA's external views, NASA photographs and dimensions in ESA and NASA documents (the shapes and positions of small parts and the size of the propulsion module are rough)
- SLIM: it was drawn lying on its side after landing; it now comes to rest upside down with its engines up, as JAXA announced. One main-engine nozzle breaks off 34 seconds before touchdown (the tumbling motion is rough). The voyage text is corrected to match
- Chandrayaan-3's propulsion module and SLIM: their body-fixed solar arrays now face the Sun on the way to the Moon and in lunar orbit
- Huygens: wrapped in insulation until it enters the atmosphere, and drops its front shield 30 seconds after the main parachute opens (when the insulation burns away and the colors and line lengths of the parachutes are rough)
- Retook the seven README pictures that showed spacecraft in their old shapes (Voyager 1 and 2, Cassini, two of Juno, Rosetta and Huygens)

## 3.15.0 (2026-12-23)

- Rebuilt the Mars Orbiter Mission, Tianwen-1, Akatsuki, Venus Express and MMX in much finer detail from ISRO, CAST, JAXA and ESA values and from published drawings, assembly photographs and frame definitions (the shapes and positions of small parts are rough)
- Fixed the solar arrays of all five, which were fixed to the body and did not follow the Sun
- Mars Orbiter Mission: the three solar panels now sit in a row parallel to the body's face, and the high-gain antenna opens out beside the body
- Akatsuki: the flat antenna, drawn too large at 1.6 m, is now about 0.9 m across, read from a JAXA drawing
- Venus Express: while the angle between the Sun and Earth is more than 90°, it flips over and points the small antenna on its opposite side at Earth
- MMX: the three modules, landing legs, antennas and solar arrays now follow the three-view drawing in JAXA's 2026 press kit. During launch the legs and arrays are folded, and they open after it separates and turns (the folding and the time of opening are rough). The voyage text is corrected to match

## 3.14.0 (2026-12-23)

- Rebuilt NEAR Shoemaker, Stardust, Deep Impact (with its impactor), Ulysses and the first Hayabusa in much finer detail from the dimensions in NASA, JPL, APL, ESA and JAXA documents and from published drawings, frame definitions and assembly photographs (the shapes and positions of small parts are rough)
- Stardust: fixed the solar arrays, which stood at right angles to the antenna, and the dust shields, which were on the wrong side. The dust collector is now out only while it was collecting (the days in 2000 and 2002 are rough), and the capsule is no longer drawn after its release on 15 January 2006
- Deep Impact: fixed how the solar array and telescopes are mounted; the high-gain antenna now turns separately from the body to face Earth, and the impactor sits at the end of the long axis
- Ulysses: the body was drawn at the size of the whole spacecraft with its booms stowed; it is now its proper, smaller size
- Hayabusa: the solar arrays are now rows of three panels lying parallel to the body
- NEAR, Stardust and Hayabusa keep their body-fixed solar arrays toward the Sun while tilting the antenna toward Earth
- Near their targets, NEAR turns its instruments to Eros, Stardust its dust shields to the direction of travel, and Deep Impact its telescopes to the comet (the distances at which they turn are rough)

## 3.13.0 (2026-12-23)

- Rebuilt BepiColombo, JUICE, Europa Clipper and Hera in much finer detail from the dimensions in ESA and NASA documents and the layouts in the ESA and NAIF frame definitions (the shapes and positions of small parts are rough)
- Fixed the solar arrays of all four, which were fixed to the body and did not follow the Sun. They now turn on their axis to follow it, and BepiColombo's tilt away as it gets closer (the angle is rough)
- BepiColombo: fixed the radiator and solar array, which were on each other's sides; it now flies with the side opposite the radiator toward the Sun (its attitudes in cruise and in orbit are estimates). After Mio's separation on 9 December 2026, only MPO is drawn, with the sunshield still attached. The voyage text is updated to match
- JUICE: fixed the direction of the magnetometer boom and added the missing 16 m radar antenna
- Europa Clipper: the radar antennas, which ran along the solar arrays, are now at right angles to them as on the real spacecraft. The direction of the magnetometer boom is fixed too
- JUICE and Europa Clipper point their high-gain antennas at the Sun as a sunshade while near it (the changeover distance for JUICE is rough)
- Hera: fixed its attitude, which pointed the camera side at Earth instead of the antenna

## 3.12.0 (2026-12-23)

- Rebuilt OSIRIS-REx, DART (with LICIACube), Lucy and Psyche in much finer detail from the dimensions in NASA, APL and JPL documents and the layouts in NAIF frame definitions and assembly photographs (the shapes and positions of small parts are rough)
- Fixed the solar arrays of all four, which were fixed at right angles to the antenna and did not follow the Sun. Those of OSIRIS-REx, DART and Psyche now turn on their axis to follow it, and Lucy keeps its whole body within 20° of the Sun (the range is rough)
- OSIRIS-REx: fixed the sampling arm, which was always extended; it is now folded as usual. The sample capsule is no longer drawn after its release on 24 September 2023
- DART: fixed the width and mounting positions of the solar arrays. It now flies with its camera toward Didymos (its attitude before impact; rough for earlier times)

## 3.11.0 (2026-12-23)

- Rebuilt Pioneer 10 and 11, Galileo, MESSENGER and Dawn in much finer detail from the dimensions and layout drawings in NASA, JPL and APL documents (the shapes and positions of small parts are rough)
- Galileo: fixed the high-gain antenna, which was drawn fully open. It is now furled until 11 April 1991 and only partly open afterwards (the opening angle is rough)
- MESSENGER: fixed the sunshade, which did not face the Sun. The solar panels tilt as the spacecraft nears the Sun (the angles are rough)
- Dawn: the solar arrays now turn on their axis to follow the Sun

## 3.10.0 (2026-12-23)

- Rebuilt Cassini, New Horizons and Voyager in much finer detail from the dimensions and layout drawings in NASA and APL documents (the shapes and positions of small parts, the size of Voyager's body, the directions of its two 10 m antennas and the arrangement of Cassini's RTGs are rough)
- Fixed some flat faces of spacecraft, rockets and landers whose sunlit and shaded brightness was reversed (for example, the deck behind Juno's antenna looked black; about 50 models)

## 3.9.0 (2026-12-23)

- Rebuilt Hayabusa2, Parker Solar Probe, Juno and Rosetta in much finer detail from the dimensions and layouts in JAXA, NASA and ESA documents (the shapes and positions of small parts are rough)
- Hayabusa2: fixed the solar arrays, which faced at right angles to the antennas, and the sampler horn, which was on the wrong side. The re-entry capsule is no longer drawn once it was released
- Hayabusa2 and Juno: their solar arrays are fixed to the body, but at times they faced away from the Sun. They now stay within 20° of the Sun, tilted toward Earth (the range is a rough choice)
- Rosetta: the solar arrays turn on their axis to follow the Sun. The lander Philae is no longer drawn once it was released
- Parker Solar Probe: the solar arrays fold into the shade of the heat shield as it nears the Sun (the angles are rough)

## 3.8.0 (2026-12-23)

- Rebuilt the International Space Station (ISS), the Hubble Space Telescope and the James Webb Space Telescope (JWST) in much finer detail from published dimensions (the shapes and positions of small parts are rough)
- ISS: every module is modeled separately, with the truss framework, radiators and robotic arm. The solar arrays turn to follow the Sun, and the arrays added later (iROSA) appear from the dates they were installed
- Hubble: the proportions of the front tube and the wider rear section now match the real telescope, with the open aperture door, the inside of the tube, equipment doors, handrails and antennas. The solar arrays turn to follow the Sun
- JWST: fixed the mirror, which was parallel to the sunshield and looked directly away from the Sun. It now stands on the sunshield and looks at right angles to the Sun. The 18 mirror segments, the secondary mirror struts, the five-layer sunshield and the spacecraft bus are modeled too

## 3.7.2 (2026-12-23)

- The Earth seen from far away was only a dim blue dot. It now shines with its real brightness (the magnitude formula of Mallama & Hilton 2018, for average cloud cover), brighter than the Moon seen from the same direction
- Fixed the sudden change in screen brightness on entering or leaving the shadow of a body, where the zodiacal light, airglow, aurora and earthlight switched in an instant. They now change over about 5 seconds going in and 3 seconds coming out, as eyes adapt (the times are rough choices; the brightness after adapting is unchanged)
- Fixed the brief freezes in shadow each time the brightness table of the zodiacal light was recalculated. The calculation is lighter and is spread over several frames, starting while still in sunlight

## 3.7.1 (2026-12-22)

- Fixed the rocket lying on its side on the launch pad for about half a second after choosing the MMX voyage. It now points straight up until liftoff. The attitude of the Jupiter entry probe and the Deep Impact impactor is guarded against the same error at the start of their trajectories
- Fixed the Moon and other bodies suddenly lighting up as you move away, where they change from a small disc to a point of light (about 2 million km from the Moon on a screen 1080 pixels high, 1.4 million km at 720). The light is now added gradually before the change
- Smoothed two more sudden changes: the Moon's brightness at the top of the Earth's atmosphere (84-120 km up), and the earthlight on the Moon's night side at 50,000 km from the Moon. The Moon seen from the ground is as bright as before

## 3.7.0 (2026-12-22)

- Added the Chinese space station Tiangong. Like the ISS and Hubble, its position is computed from CelesTrak orbital elements (within 15 km of JPL Horizons within 6 hours of the epoch, drifting further off away from it). It changes shape as it was assembled, from the Tianhe module alone in April 2021 to the finished T shape with Wentian and Mengtian in November 2022, and its solar wings turn to follow the Sun. The size of the Tianhe wings and the fine details are approximate, and docked Shenzhou and Tianzhou craft are not drawn
- Fixed the far end of the ISS sometimes being cut off when seen from close by
- Updated the orbital elements of the ISS and Hubble to 21-22 December 2026 and the observed ΔT to 21 November 2026
- Updated the James Webb Space Telescope's trajectory to JPL's revised forecast from 2027 on (a difference of up to about 100 km)

## 3.6.0 (2026-12-22)

- The Earth's aurora is now drawn as it is on an ordinary day: a band around each magnetic pole on the night side, brightest around midnight, and dimmer and closer to the pole in the evening and on the day side. Its brightness comes from OVATION Prime (Newell et al. 2010), a model built from DMSP satellite observations, run with the median of six years of solar wind records, and it varies with the season. Its position comes from tracing the field lines of the geomagnetic model IGRF-14
- The band on an ordinary day is about as bright as the Milky Way, too dim for the eye to see much colour, so it is shifted towards grey and only the bright edge, where the light adds up seen from the side, stays green (the amount is an estimate). The brightness of the red light and the vertical spread are also estimates
- The arcs and curtains, and the changes from day to day and minute to minute, cannot be reproduced from a date and are not drawn. Nor is the aurora drawn where the Sun is in view or in sunlit sky (daylight scenes look the same as before)

## 3.5.0 (2026-12-22)

- The zodiacal light is now drawn: sunlight scattered by dust between the planets, reaching along the ecliptic from the side of the Sun, seen from the ground after dusk and before dawn, from the night side of the Earth, the Moon and other bodies, and in the shadow of a body (with the gegenschein opposite the Sun). Its brightness comes from the observed table (Leinert et al. 1998, as published by STScI) and, near the Sun, from fits to STEREO and SOHO observations, on the same scale as the Milky Way (the match between the two is an estimate). The dust plane is tilted 3° from the ecliptic, and the light fades with distance from the Sun and is absent beyond 3.3 AU. The "Milky Way & nebulae" setting turns it off
- The Earth's airglow is now drawn: above the edge of the night side, a yellow-green layer at 90–97 km and a faint red one at 270 km (zenith brightness: averages from Noll et al. 2012). The edge is many times brighter than the Milky Way, so it is toned down. The layer thickness is an estimate, and day-to-day changes and auroras are not included
- Neither is drawn where the Sun is in direct view, because its glare hides them (daylight scenes look the same as before)
- In the same darkness, the night side of the Moon is now visible by earthshine. Its brightness follows the phase of the Earth seen from the Moon, at a level chosen to be easy to see

## 3.4.0 (2026-12-22)

- Enceladus now has its geysers, erupting from the fractures ("tiger stripes") at its south pole: 98 jets whose positions and directions are known from Cassini images (Porco et al. 2014), plus the ice grains spreading around them. The plume glows when you look toward the Sun through it and is almost invisible from the sunlit side. Its brightness follows the moon's orbit and peaks when Enceladus is farthest from Saturn. The real plume is hundreds of times dimmer than sunlit ground, so it is brightened 15 times. The width of the jets is an estimate
- Io now has its volcanic plumes: long-lived ones such as Prometheus, and those that Galileo and New Horizons saw only for a time (such as Tvashtar in 2007), at their measured positions and heights, drawn as umbrellas of dust falling back on ballistic paths. The brightness is matched to measurements of Prometheus; the density of the other plumes is an estimate. Loki's 1979 plumes are not included
- In the Japanese text of the Cassini voyage, one spelling of Enceladus now matches the rest of the app

## 3.3.1 (2026-12-21)

- In the animation at the top of the README (docs/screenshots/demo.webp), dark space (especially in the final launch scene) and the sky while entering the atmosphere broke up into blocks. It is now encoded with Pillow's libwebp at quality 85 instead of ffmpeg at quality 70 (10.7 MB to 18.9 MB)

## 3.3.0 (2026-12-21)

- The image at the top of the README is now a 20-second animation (docs/screenshots/demo.webp): descending from 60,000 km above Japan into the atmosphere (about 9 km up; high up, time runs at 1 hour per second so Earth's rotation shows, and slower lower down), warping to Saturn and backing away to watch its moons orbit at 1 day per second, Apollo 15 landing on the Moon, and the Artemis II launch. All of it was captured in the app (the descent to Earth frame by frame, changing the position and time for each frame)
- With the testing options, reverse thrust from --brake-at continued after --stop-at had stopped the ship; it now stops there

## 3.2.0 (2026-12-20)

- After warping to a spacecraft resting on a surface, such as SLIM or Chandrayaan-3 on the Moon, that spacecraft became the reference frame, so the surface display (place, latitude and longitude, the target's altitude and azimuth, rise and set times, the horizon) did not appear even on the ground, and the compass was based on the spacecraft instead of the Moon. When the reference frame is a spacecraft on a surface, the surface display and the compass now use the body it stands on (the reference frame stays the spacecraft, so the ship still moves with it when it is placed again on newly loaded terrain)

## 3.1.0 (2026-12-19)

- Parts of orbit lines passing in front of a body were painted over by the body. Orbit lines are drawn before the bodies, and each body is drawn with the depth cleared, so wherever a line overlapped a body's disc it vanished, whether it was in front or behind. Near Earth, the near half of the ISS and Hubble orbits disappeared and only the arcs at Earth's sides showed, so a satellite in front of Earth seemed to be off its orbit (its position was right). After the bodies are drawn, the parts of the lines in front of them are now drawn again (this also applies to moon orbits close to planets, spacecraft tracks around bodies and the gravity-mode orbit prediction; lines behind bodies stay hidden as before)

## 3.0.0 (2026-12-18)

- Added JAXA's Martian Moons eXploration (MMX), launched on 20 October 2026 and due at Mars in August 2027. The trajectory is JAXA's orbit determination in JPL Horizons (JAXA's prediction after 6 December 2026) up to 16 January 2027; it will differ from reality if plans change. It is also added to the spacecraft voyages
- The launch of MMX on H3 flight 10 (H3-24L) is now shown, with 7 new voyage scenes from Tanegashima's Yoshinobu Launch Complex pad 2: liftoff, SRB-3 separation, fairing separation, first-stage separation, parking orbit, the burn toward Mars and MMX's separation. Up to the second stage's first cutoff the path is built to pass through the flight plan in JAXA's launch plan document (time, altitude and inertial speed at each event; within 1 km and 0.1 km/s of the table), the 20 s between first-stage cutoff and second-stage ignition is a gravity-only path, and after that it follows the pre-launch planned path in Horizons (the 12.6 km step to the actual orbit determination is blended smoothly). The pad position is from The Space Devs' Launch Library. The dropped SRB-3s, fairing halves, first stage and second stage drift away under gravity alone for a short while. The rocket's finer shape, the path between events, how the dropped parts move apart and spin, and how MMX turns after separation are estimates (also stated on screen)
- In the browser-versus-desktop position comparison (tools/web_positions.py), the browser's position dump, made after the terrain had loaded, could use the launch path raised by the terrain height. Both dumps now use the same terrain-free setting (nothing changes on screen)

## 2.99.0 (2026-12-18)

- While a Mars rover (Curiosity and others) was the target, drawing its driven path recomputed the ground height at every point of the path (3,874 points for Curiosity) every frame, about 50 ms per frame. The points are now kept and recomputed only when the elevation data changes (about 2 ms, same positions). Finding the path segment for the current time now uses a binary search (same segment)

## 2.98.0 (2026-12-16)

- When warping to a small body, the body sat below the center of the screen (2.1° for Dimorphos, 1.0° for Apophis, 0.9° for Itokawa). The camera is 13 m above the ship; warps to spacecraft lowered the ship by that much, but warps to bodies did not. Warps to bodies now lower it too (within 0.02° for every body)

## 2.97.0 (2026-12-16)

- The Moon is now within 5 km of JPL Horizons (DE441) over the whole date range (2999 BC to AD 2999) too. A trajectory of the difference from Horizons (about 330,000 points) is added to Meeus's series (and its long-term correction). Until now the Moon seen from Earth was off by a median of 10.5 km and up to 200 km (in 2891 BC) at 240 random times (now a median of 2.3 km and at most 4.9 km). As a result assets/probes.bin grows from 13.5 MB to 22.7 MB, the data the browser version loads at startup from 31.6 MB to 40.7 MB (30.9 MB to 40.0 MB as sent with gzip), and restoring the data at desktop startup takes about 0.07 seconds longer
- When warping to a spacecraft on the ground, at some rotation angles of the body the ship ended up too close to the ground and was pushed up, leaving the spacecraft up to 2.7° off the center of the screen (with NEAR Shoemaker on Eros, beyond the 2.5° limit of the checks at some dates and times). The view now looks down more steeply until neither the ship nor the camera touches the ground
- In the checks (tools/run_checks.py), the position check now holds the Moon to 6 km and has 5 more points near both ends of the date range, 2,281 in all (tools/fetch_ephem_ref.py). Added tools/moon_series.py, a Python port of the Moon series (used to make the difference trajectory)

## 2.96.0 (2026-12-15)

- Mercury, Venus, Earth and Mars are now within 50 km of JPL Horizons (DE441) over the whole date range (2999 BC to AD 2999). A trajectory of the difference from Horizons (about 130,000 points) is added to the VSOP87 series. Until now they used the series alone, which was off by 1.5″ in 1500–2500, and in 2900 BC by about 10,000 km for Mars and 3,400–5,200 km for Mercury to Earth (the largest at 240 random times). To keep the difference trajectory small, the series for Mercury to Mars now keeps 3,341 terms instead of 1,420
- The trajectory data of the spacecraft and other bodies (assets/probes.bin) is now compressed without losing anything (tools/probes_codec.py: the points are split into columns, stored as differences from the previous point and compressed with DEFLATE; on loading, CRC-32 checks that they are restored exactly). Even with the difference trajectories above, it shrinks from 16.5 MB to 13.5 MB, and the data the browser version loads at startup from 34.5 MB to 31.6 MB (31.8 MB to 30.9 MB as sent with gzip). Restoring the data makes startup about 0.1 seconds longer
- In the checks (tools/run_checks.py), the position check now holds Mercury to Mars to 60 km too. A new item (websize, display only) shows the size of the browser version's startup data next to that of the previous release. --check-assets also checks that the trajectory data could be restored

## 2.95.0 (2026-12-15)

- Jupiter, Saturn, Uranus, Neptune and Pluto now follow the JPL Horizons trajectories of their systems' barycenters (DE441) over the whole date range (2999 BC to AD 2999). Until now Jupiter to Neptune used VSOP87 and Pluto orbital elements, which were off in 2900 BC by 86″ for Jupiter, 100″ for Saturn, 88″ for Neptune and 0.19° for Pluto (about 20 million km), and even by 6.7″ for Neptune in 1500 (about 150,000 km) and 30″ for Pluto in 2026 (about 900,000 km). They are now within 60 km of Horizons. The shipped data (assets/probes.bin) grows by about 6 MB
- Each planet is now placed off its system's barycenter, opposite its large moons (Pluto about 2,130 km, as Charon has 12% of its mass; Saturn about 290 km, Jupiter up to about 230 km, Neptune about 75 km). Until now the planets sat at the barycenters. This agrees within 3 km with the planet centers seen from the barycenters in Horizons. Charon's mass is now the Horizons value (GM 106.10 km³/s², Brozović & Jacobson 2024)
- The Horizons trajectories of the asteroids and comets visited by spacecraft now cover 1900–2100 instead of 1980–2070 (about 2.7 MB more data). With these two changes, the data the browser version loads at startup grows from 25.6 MB to 34.5 MB
- The checks (tools/run_checks.py) now open the local browser build (build-web) and check that it puts every body at the same position as the desktop version at 40 times (failing if there is no browser build or it is older than src or assets). tools/web_positions.py also uses 40 times instead of 8
- The position check (tools/ephem_ref.json) now has 2,276 points: Jupiter to Pluto within 60 km at the barycenter and 10 km for the offset of the planet center from it, and Mercury to Mars within 10″ over 2900 BC to AD 2900

## 2.94.0 (2026-12-14)

- The fitting of moon orbits is fixed. The search for the rate at which the periapsis turns was too coarse: it missed Mimas's periapsis, which turns every half year, giving an eccentricity of 0.0007 instead of 0.02, and Phobos got 0.003 instead of 0.015. The precession rates of the orbital planes were JPL's three-digit table values, so over 90 years of dozens of turns the planes drifted (2.6° for Mimas, 2.2° for Phobos). Both are now fitted by fine scans, and Mimas gets the term at a third of its libration period and Miranda a 12.5-year swing. Differences from JPL Horizons: Mimas 4.0° to 0.44°, Phobos 2.7° to 0.09°, Miranda 1.7° to 0.24°, Iapetus 1.6° to 0.17°, Europa 1.2° to 0.14°; every moon is now within 0.5°
- The asteroids and comets visited by spacecraft (22 bodies, including Ryugu, Bennu, Itokawa, Didymos, Churyumov-Gerasimenko and Apophis) follow their JPL Horizons trajectories for 1980–2070. Their orbital elements were fitted only around the visits and were far off in other years (Bennu by 107° in the 1980s, Churyumov-Gerasimenko by 176° in the 2060s, the Jupiter Trojans by 20–26°). Before and after, they follow two-body orbits from the ends of the trajectories (estimated). The shipped data (assets/probes.bin) grows by 2.2 MB
- The orbit lines of bodies with trajectories are redrawn from their current position and velocity. They were ellipses from the J2000 elements, so after its orbit changed at the 2029 Earth approach Apophis was up to 0.14 AU (21 million km) off its line. Comet perihelion and Earth-approach events and tail directions also use the trajectories
- The ISS and Hubble orbital elements are from 13 December 2026 (they were from 28 October, and drift by hundreds of km within days)
- A new tool, tools/update_time_data.py, refreshes the observed ΔT and the ISS and Hubble orbital elements (from JPL Horizons, IERS and CelesTrak, rewriting the source and the README). The checks (tools/run_checks.py) fail when the elements are more than 45 days old or the observed ΔT ends more than a year ago
- A new tool, tools/web_positions.py, checks that the browser version puts every body at the same position as the desktop version (8 times; the URL parameter dump= prints the positions to the console once the background data has arrived)

## 2.93.0 (2026-12-14)

- The slowing of Earth's rotation (ΔT) now uses observed values (JPL Horizons and IERS) from 1962 to November 2026. It came from a predicting expression from 2005 on, larger than observed by 1.5 seconds in 2015, 4 seconds in 2022 and 6 seconds in 2026. Spacecraft trajectory times (converted from dynamical time to universal time) were off by that much, and DART reached Dimorphos 4 seconds early. For 2027–2150 a prediction joins the last observed value smoothly to the long-term expression (about 87 seconds in 2050)
- Dimorphos's orbit is fitted to JPL Horizons (the plane, the size and period before and after DART's impact, and its position at the impact). The plane was a placeholder near the ecliptic and the position along the orbit was taken from DART's trajectory, 72° off (now within 0.6° before the impact and about 7° after). DART reaches Dimorphos exactly at the impact time
- Pluto's orbit is refitted to JPL Horizons, with terms in the square and cube of time in its mean longitude. It used JPL's values for 1800–2050 and was 7° off in AD 0 and 26° in 2900 BC (now within 0.19° over 2900 BC to AD 2900; 58″ to 56″ in 1950–2100)
- Moons other than the Moon and Dimorphos get eccentricity and the slow turning of their orbital planes and periapses, refitted to JPL Horizons for 1980–2070. They were on circular orbits with fixed planes, up to 14° off for Triton, 8.9° for Miranda and 8.2° for Phobos (now mostly within 1°; at most 4.0°, Mimas). Their time is now dynamical time instead of universal time (they lagged by ΔT, 0.9° for Phobos). Triton's inclination is set to 156.82° as measured in Horizons
- The positions of the ISS and Hubble now include the precession from the equator of date their elements refer to to J2000. They were left 0.36° turned in 2026, 21–33 km from Horizons within 6 hours of the epoch (now within 12 km)
- Parker Solar Probe keeps orbiting the Sun on its last orbit after its data ends on 30 December 2032 (estimated; it used to disappear)
- In spacecraft voyages, the up direction of the camera near the spacecraft turns no faster than 1.5° per frame. When the view passed near the north or south of the ecliptic it rolled by up to 21° per frame (SLIM, 25 December 2023)
- In spacecraft voyages, time is held to half an orbit per second on screen while the camera moves away to show the whole orbit and back. The body used to fly around the screen during those moves (13 seconds for SLIM at the "fast" voyage speed, up to 17 orbits per second), and when that pace lasted less than 12 seconds the distant view was not used (7 seconds for Venus Express at "fast", 3 orbits per second). Venus Express now also gets the distant view at "fast", and the body no longer flies around. Voyages get 2–6 seconds longer for each such orbiting stretch (Chandrayaan-3, SLIM and Venus Express)
- The checks (tools/run_checks.py) add two: the positions of all bodies against 1,995 JPL Horizons points (tools/ephem_ref.json, made with tools/fetch_ephem_ref.py) within the accuracy stated in the README, and the acceleration other than gravity at the 616 places where spacecraft trajectories were joined at solution seams, in the shipped assets/probes.bin (over the windows in tools/probe_blends.json written by tools/make_probe_assets.py). Pluto's fit is tools/fit_pluto.py

## 2.92.0 (2026-12-13)

- Fixed the propagation of very elongated orbits between data points (Akatsuki's Venus orbit has an eccentricity of 0.93), which now and then missed the solution. Since 2.85.0, Akatsuki, Mangalyaan and others were sometimes shown tens of millions of km away for a moment, and their orbit lines flickered. The solution is now always kept bracketed
- The simulator now uses a double-precision pi. It used raylib's single-precision value (relative error 2.8e-8), so spin angles, moon positions and periods drifted in proportion to the years (in 2026, about 0.1° in Earth's rotation and 410 km for Io; 12,500 km for Io in 2821). Periods of spacecraft that keep circling on their last orbit after their data ends were off too, and Stardust jumped 28.8 km where its data ends
- Values that had been tuned to cancel that drift are fixed. The Moon's long-term correction is refitted to 576 positions from JPL Horizons (DE441) between 2950 BC and AD 2800 (the remaining difference goes from 85″ to 15″ RMS; the 9 solar eclipses from 763 BC to AD 2950 now agree with NASA's catalog within 1 minute instead of 4). The 0.0033° added to SLIM's landing longitude is removed (it lands at the published 25.2510° E)
- Before its 1986 perihelion, Halley's Comet now follows the orbit of each return and moves smoothly to the next one around aphelion (the middle half between two perihelia). It used to switch orbits in 1948, where its position jumped
- The rates of change of asteroid and comet orbital elements are no longer applied outside the years they were fitted to (for example 2004–2012 for Comet Tempel 1); the elements stay at the end values. Centuries away the elements used to keep drifting, and Comet Tempel 1's orbit broke down in AD 51 and garbled the screen
- Fixed OSIRIS-REx's trajectory on 1 February 2019. Where two orbit solutions were joined, the two paths passed on opposite sides of Bennu, and the joined path swung around Bennu (3,700 times Bennu's gravity; 4 times after the fix)
- Fixed NEAR Shoemaker's trajectory on 20 December 1998. The rendezvous burn toward Eros started at 22:00 UT and was aborted within seconds (a change of 9.3 m/s). The orbit solution changes at the same moment with a 12 km jump in position, and the burn used to be stretched over 12 hours along with it. The burn now stays at its time, and only the position jump is faded out over the next 12 hours
- The checks (tools/run_checks.py) add a motion check of every body (--check-motion): about 44 million samples over the whole date range test for position jumps and NaN, for planets, moons, small bodies, spacecraft, Apollo and Artemis and lander descents. The eclipse check is tightened to 3 minutes and 2°. The spacecraft trajectory tool now stops if a joined path has a large non-gravitational acceleration (100 times gravity)

## 2.91.0 (2026-12-13)

- In spacecraft voyages, while the camera moves to and back from the distant view of the body and its orbit, it now turns no faster than 1.5° per frame (1/60 second on screen). When Chandrayaan-3 came back to the spacecraft before the separation from its propulsion module, the close view and the distant view pointed almost opposite ways and the camera turned 3.2° per frame (the lag is made up in about 2 seconds). SLIM and Venus Express are unchanged
- While a spacecraft circles a body on a short orbit without the distant view (when the pace of more than half an orbit per second on screen lasts only briefly), time now runs no faster than half an orbit per second (unless that would take more than 6 seconds on screen). MESSENGER's final Mercury orbits go from up to 0.58 to 0.5 orbits per second (about 0.5 seconds longer)

## 2.90.0 (2026-12-13)

- Replaced Parker Solar Probe's trajectory with newer JPL Horizons data (the solution revised on 11 December 2026). In 2.87.0 it kept its previous data, because the Horizons data froze from 16 November 2026. Before today, the largest difference from the old data is 3,800 km. The data now runs until 30 December 2032 instead of 30 December 2029, with perihelia at 9.85–9.86 solar radii about every 88 days

## 2.89.0 (2026-12-12)

- In spacecraft voyages, the view that moves away to show the body and the orbit together is now used only when that pace (faster than half an orbit per second on screen) lasts at least 12 seconds on screen between scenes. MESSENGER's final Mercury orbits last only about 2.5 seconds, so the camera came back before it had finished moving away, and for about a second neither Mercury nor the spacecraft was on screen. MESSENGER is shown from beside the spacecraft as before. Chandrayaan-3, SLIM and Venus Express are unchanged

## 2.88.0 (2026-12-12)

- In spacecraft voyages, while the spacecraft circles a body on a short orbit (faster than half an orbit per second on screen), the camera now moves away from behind the spacecraft and shows the body and the orbit together, from obliquely above the sunlit side. Until now the camera followed right behind the spacecraft, so the body jumped around the screen while the spacecraft went round several times a second. This view is used for Chandrayaan-3's and SLIM's lunar orbits, Venus Express's Venus orbit and MESSENGER's final Mercury orbits. The change takes about 5 seconds on screen: the camera first pulls straight back from the spacecraft and then swings round the body (in reverse order on the way back). It returns to the spacecraft before scenes where time slows down. Chandrayaan-3's Earth orbits (up to 0.45 orbits per second) look as before

## 2.87.0 (2026-12-11)

- Replaced BepiColombo's trajectory with newer JPL Horizons data. It still had the planned 58-hour Mercury orbit (the insertion burn actually ended early, leaving a 75-hour orbit). The new trajectory enters a 74-hour orbit and then shrinks it with burn after burn, to about 8 hours by mid-December and about 3 hours by late February 2027 (planned after December 2026). A voyage note now says so
- Also replaced the trajectories of the spacecraft in operation (Juno, JWST, JUICE, Europa Clipper, Lucy and Psyche) with newer Horizons data. Before today, the largest difference from the old data is 340,000 km for Psyche (from October 2026); the others are within 1,500 km. JWST's data now runs until December 2031 and Psyche's until 26 February 2029, while Lucy's ends earlier, on 12 March 2033 (Horizons revised its solution). Parker Solar Probe keeps its previous data, because its Horizons data freezes from 16 November 2026 and sits at the Sun's center from the 23rd (a problem on the Horizons side). OSIRIS-REx's Horizons data had not changed

## 2.86.0 (2026-12-11)

- Replaced the trajectories of Hera and Hayabusa2 with newer JPL Horizons data. Hera's ended on 4 November 2026, so it was not shown now (December) while it operates at Didymos; it now runs until 12 January 2027. Hayabusa2's now runs until 4 March 2027 instead of 31 December 2026 (other spacecraft trajectories are unchanged)
- Ulysses (2009), Stardust (2011), Deep Impact (2013) and LICIACube (2023), which still orbit the Sun after their missions ended, no longer disappear when their data ends and keep orbiting the Sun on their last orbits (an estimate, like Dawn and the others; in reality the planets' gravity slowly changes their orbits, so positions years ahead are rough, especially for Ulysses, which swings out near Jupiter's orbit). As the target, their recorded trajectory is still drawn, with the current orbit on top. Their voyage notes now say they still orbit the Sun and that positions after the data are estimates
- The last Venus Express note now says its bare carrier signal was still picked up until mid-January 2015, after contact was lost, before it fell into Venus's atmosphere

## 2.85.0 (2026-12-11)

- Like Dawn, the Mars Orbiter Mission and Akatsuki no longer disappear when their trajectory data ends (1 April 2022 and 25 April 2024) and keep orbiting Mars and Venus on their last orbits (both are thought to still be orbiting after contact was lost, but their positions after the data are estimates; Akatsuki swings out to about 370,000 km from Venus, where the Sun's pull actually changes its orbit over time, which is not included). Their voyage notes now say when contact was lost and the missions ended (the Mars Orbiter Mission in April 2022, with ISRO declaring the end that October; Akatsuki in April 2024, with JAXA ending operations on 18 September 2025) and that the positions after the data are estimates
- The line of a spacecraft that keeps orbiting after its data ends is now drawn with points at equal steps along the orbit (they were equal steps in time, so on an elongated orbit the part close to the body was angular)
- The system map (F3) now draws spacecraft trajectories over the same spans as the 3D view: half an orbit either side of the present for the parts around the Sun of spacecraft that are not the target (it drew them in full, bundling lines in the inner part of the Sun-centered map), one orbit either side while the listed spacecraft orbit a body, and the current orbit for spacecraft that keep orbiting after their data ends

## 2.84.0 (2026-12-11)

- Dawn no longer disappears after its mission ended on 1 November 2018 and keeps orbiting Ceres to this day (as it really does, and it will not crash for at least 20 years). This is an estimate that continues the two-body orbit from the last position and velocity in its trajectory data (27.3 hours per lap, 506–4,465 km from Ceres's centre), without the slow changes from Ceres's shape and the Sun's gravity (the info card and a voyage note say so). Its line covers half an orbit either side of the present, like the other orbiters

## 2.83.0 (2026-12-11)

- The trajectories of spacecraft and the orbits of asteroids that are not the target are no longer drawn at the distances where their names and markers are hidden (more than 1 AU from the ship), where only bare lines were left. Within 1 AU, asteroid orbits are drawn a little fainter than those of planets and moons
- The orbits of the dwarf planets Ceres and Eris and of comets, which 2.82.0 drew only for the target, are drawn again as strongly as the planets' (it was confusing for them to vanish when not the target)

## 2.82.0 (2026-12-10)

- Seen from far from the Sun, the region inside Jupiter's orbit was a tangle of lines in which even the planets' orbits were lost. The Sun-centred part of the trajectory of a spacecraft that is not the target is now drawn only half an orbit either side of the present (using the period around the Sun from its current position and speed, at most 1,000 days, or 365 days either side on an orbit escaping the Sun) instead of from launch to end (the target spacecraft is still drawn in full). The orbit lines of asteroids and comets (including Ceres and Eris) are drawn only when they are the target (there are over 20 inside Jupiter's orbit alone, burying the planets' orbits)
- Spacecraft trajectories no longer have a stray straight line drawn after passing a planet or other body, from the start of the Sun-centred part to where that body is now (the first point of the part was computed from the preceding planet-centred part, added to the planet's current position)

## 2.81.0 (2026-12-10)

- In the desktop version, the screen no longer freezes for about 0.15 seconds when approaching the Moon or Mars (at about 1,300 km and 4,000 km up). When the fine elevation window has to be built with the screen waiting, it is now built on all CPU cores (from about 0.16 to 0.03–0.04 seconds on a 12-core test machine, with results identical to the bit), and a window left unused after flying away is kept and reused on returning to the same area instead of being rebuilt every time

## 2.80.0 (2026-12-10)

- ESA's Venus probe Venus Express joins the spacecraft voyages (with a simple model, in which the proportions of the solar panels and the faces the antennas sit on are approximate, and notes for the cruise): from launch on 9 November 2005, through its roughly 50-minute Venus orbit insertion burn on 11 April 2006, to its working orbit on 7 May, about 250 × 66,000 km high and 24 hours per lap. It keeps orbiting Venus until contact was lost on 28 November 2014 (ESA's orbit-determination trajectory in JPL Horizons). Where it jumps at the seams between solutions (17 places, including 10,600 km a day and a half before arrival), it is joined with gravity calculations. With points every 10 minutes, the trajectory does not show it dipping to about 130 km in the atmosphere in 2014 (a card says so). Its line around Venus covers one orbit before and after the present, like Akatsuki's. The event list gains its arrival
- Seams left in 2.79.0 are repaired (the path where they overlap burns is an estimate): Deep Impact near Comet Tempel 1 (the 131 km jump in the middle of the divert burn after releasing the impactor is rebuilt by blending the gravity paths before and after the burn, and the 81 km jump at 00:00 on 7 July is joined too), Chandrayaan-3 30 minutes after its burn on 20 July 2023 (130 km), and Stardust just after launch (365 km; the first two points are replaced by a path traced back with gravity from the third)
- A note in the Mars Orbiter Mission cruise says that its trajectory around Mars is repaired (about 270 seams; the path around each is an estimate)

## 2.79.0 (2026-12-10)

- Japan's Venus probe Akatsuki joins the spacecraft voyages (with a simple model, in which the proportions of the solar paddles and the camera positions are approximate, and notes for the cruise): from launch on 20 May 2010, through its Venus orbit insertion burn on 6 December, which stopped after about two and a half minutes when a valve in the line pressurizing the fuel was jammed by salt deposits, its pass 550 km above Venus, and five years circling the Sun, to its second try on 6 December 2015 with small thrusters meant for turning the spacecraft, which put it into orbit around Venus. It keeps orbiting Venus until 26 April 2024 (the JPL Horizons orbit-determination trajectory; contact was lost in April 2024). Where its trajectory around Venus jumps at the seams between solutions (279 places), it was joined with gravity calculations as for the Mars Orbiter Mission (a card says so). Its line around Venus covers one orbit before and after the present, like the Mars Orbiter Mission's. The event list gains its arrival
- Where the trajectories of the following spacecraft jump at the seams between orbit-determination solutions near planets and other bodies, they are joined with gravity calculations (burns and the closest approaches of flybys are told apart by how the velocity changes and kept as they are; a few hours to a day around each seam is an estimate): Voyager 1 (64,000 km, 65 million km from Saturn) and 2, Pioneer 10 (19,000 km) and 11, Galileo (37 places in eight years around Jupiter, up to 407 km), Cassini (59 places in 13 years around Saturn, up to 2,883 km), New Horizons, Parker Solar Probe, Juno, Rosetta, Hayabusa2 (at Earth in 2015 and 2020), OSIRIS-REx (at Earth in 2016), the James Webb Space Telescope (285 km), BepiColombo, Europa Clipper, Hera, MESSENGER, Dawn (423 km approaching Ceres), NEAR Shoemaker (at Eros in 1998), Stardust, Deep Impact (at Earth in 2007), Ulysses and Chandrayaan-3 (while circling Earth)
  - Stardust's 2009 Earth flyby altitude changes from 9,127 to 9,157 km (a seam after closest approach is repaired; this matches NASA's figure). Hera's arrival at Didymos changes from 17:13 to 17:48 UTC (the original data comes within 200 km at about 17:50)
  - Not repaired: Deep Impact and its impactor near Comet Tempel 1 (the jump coincides with the flyby craft's burn after releasing the impactor) and Stardust just after launch (the jump is at the second data point). The seam 30 minutes after Chandrayaan-3's burn on 20 July leaves too little time to blend in, so its 130 km jump only becomes a 44 km bend

## 2.78.0 (2026-12-10)

- Japan's SLIM lunar lander joins the spacecraft voyages (with a simple model, whose details are approximate, and notes for the cruise): from launch on 7 September 2023, through the lunar swingby, the farthest point from Earth, capture into lunar orbit, lowering to a 600 km circular orbit, lowering the lowest point to 15 km and the start of the powered descent, to landing beside the crater Shioli west of Mare Nectaris at 15:20 UTC on 19 January 2024. It stays on the surface afterwards, lying on its side with its solar cells facing west as it really did. The landing site is also added to the "Surface" search tab
  - SLIM's JPL Horizons trajectory is stitched from many solutions: it jumps at the seams and is offset for two weeks, so it was repaired by joining those parts with gravity calculations (a few hours to a day around each seam is an estimate, as a card says). The data ends 6.4 km above the surface and about 1 km from the landing site, so the spacecraft is moved there gradually during the descent
- The Mars Orbiter Mission's trajectory around Mars no longer looks like a messy bundle of offset lines. The Horizons trajectory is stitched from orbit-determination solutions and jumped at 270 seams; these were joined with calculations of Mars's gravity (including its oblateness). The Mars orbit insertion burn and the January 2017 manoeuvre are kept as they are
- The same repair is applied where the following trajectories jumped at orbit-determination seams (burns are told apart by how the velocity changes, and kept as they are)
  - Hayabusa2: near Earth after launch (5 and 9 December 2014, about 2,000 km)
  - Hayabusa: on the way back to Earth (9 June 2010, 1,758 km)
  - OSIRIS-REx: at Bennu (3.3 km on 31 January 2019, 26 km on 1 January 2021 and others)
  - NEAR Shoemaker: approaching Eros (January–February 2000, 16–46 km)
- While the Mars Orbiter Mission (Mars), MESSENGER (Mercury), Dawn (Vesta and Ceres), SLIM (the Moon) and OSIRIS-REx (Bennu) orbit their bodies, their trajectory lines now cover one orbit before and after the present, drawn in steps of about 2° as seen from the body. Before, 60 days either side were drawn, piling up dozens of orbits, and long gaps between points looked angular. OSIRIS-REx's trajectory at Bennu is now stored to 2 m. Other spacecraft lines are drawn as before

## 2.77.0 (2026-12-09)

- Three Indian and Chinese spacecraft join the spacecraft voyages (with simple models, whose details are approximate, and notes for the cruise)
  - Mars Orbiter Mission (India's Mars orbiter): from launch on 5 November 2013, through the burn for Mars at 19:19 UTC on 30 November after raising its apogee around Earth, to entering Mars orbit on 24 September 2014. Its arrival card and the event list now describe it (the first Asian nation, and the first on its first attempt, to reach Mars orbit)
  - Tianwen-1 (China's Mars mission): from launch on 23 July 2020 to closest approach to Mars (614 km up) on 10 February 2021. The JPL Horizons trajectory is an unofficial one derived from volunteers' observations and does not include the capture burn, so the voyage ends at closest approach (the card says so)
  - Chandrayaan-3 (India's lunar lander): from launch on 14 July 2023, through raising its apogee around Earth, the burn for the Moon, capture into lunar orbit, separation from the propulsion module and the start of the powered descent, to landing near the Moon's south pole (69.4° S) around 12:33 UTC on 23 August. The propulsion module flies on after separation. Burn times were found from the accelerations in the trajectory. The Earth-centered trajectory joins the Moon-centered one directly, without a Sun-centered piece in between, and the map at the top right is Earth-centered as for Apollo. The lander stays on the surface afterwards (fixed to the ground including the wobble of the Moon's axis)
- The "Surface" search tab gains landing sites on the Moon and Mars: the Soviet Luna 9, 16, 17 (Lunokhod 1), 20, 21 (Lunokhod 2) and 24, China's Chang'e 3, 5 and 6, India's Chandrayaan-3, and on Mars, Mars 3 (a candidate site) and Utopia Planitia for Tianwen-1 and Zhurong. Lunar coordinates are those LROC measured by finding the hardware in its images (Luna 9 is an estimate; Chandrayaan-3 is from ISRO)

## 2.76.20 (2026-12-08)

- The "Departing Earth" card of a spacecraft voyage now gives the actual launch time (for Voyager 1: "It was launched at 1977-09-05 12:56 UTC (the published trajectory starts 1 h 13 min later, here)"). A voyage starts where the published trajectory starts, after separation from the rocket, 13 minutes to 1 day 5 hours (NEAR Shoemaker) after launch. The time since launch at the top left and the years on extended-mission arrival cards now count from this launch time too (they used to count from the start of the trajectory). Launch times come from JPL Horizons' description of each spacecraft; those it lacks, and Voyager 1, which it dates 6 September, come from NASA's NSSDCA and mission pages (for Galileo and Ulysses, the Space Shuttle's liftoff)

## 2.76.19 (2026-12-08)

- The "years since launch, gravity assists, AU flown" line on the arrival card of an extended mission now counts from launch too, matching the time since launch at the top left (it used to count from the start of the leg: OSIRIS-APEX at Apophis goes from 5.6 years, 3 assists and 38.3 AU to 12.7 years, 5 assists and 79.8 AU, and Stardust NExT at Comet Tempel 1 from 4.9 years, 1 assist and 27.6 AU to 12.0 years, 3 assists and 58.5 AU). The distance flown before the leg is added by following the trajectory, the same way as within the leg

## 2.76.18 (2026-12-08)

- The time since launch at the top left of a spacecraft voyage now counts from launch on extended missions and other later legs too (it used to count from the start of the leg: at the end of Ulysses's mission it showed 14 y 291 d instead of 18 y 267 d)
- Fixed warps to NEAR Shoemaker, resting on Eros, sometimes leaving it 2-3° off the centre of the view (about 0.03° for Rosetta, as its comet spins slowly). Near a surface the ship turns with the body, but not during the 0.8-second warp arrival effect, so it fell a few metres behind the spacecraft riding on the spinning body (the direction depends on the rotation phase, so it came and went with the time of day)

## 2.76.17 (2026-12-08)

- Fixed Ulysses disappearing in the last scene of its voyage (the end of the mission at 20:15 UTC on 30 June 2009). The trajectory's daily points fell at the launch time of day, so the data stopped at 19:05 (dynamical time) that day. That day now has points every 10 minutes, up to 20:30

## 2.76.16 (2026-12-08)

- Added Ulysses to the spacecraft voyages (ESA and NASA: launched on 6 October 1990, it left the plane of the planets with a Jupiter flyby on 8 February 1992 and reached 80.2° south over the Sun's south pole on 13 September 1994). `&leg=2` covers its three passes over each pole of the Sun up to the end of the mission, when its transmitter was switched off at 20:15 UTC on 30 June 2009. The polar passes are timed where the trajectory reaches its highest solar latitude
- Added the original Hayabusa's return to Earth to the spacecraft voyages, from 26 January 2009 on the way home, where JPL Horizons' trajectory begins, until it enters Earth's atmosphere at 13:51 UTC on 13 June 2010 (the data stops at about 190 km up). The outbound trip and the stay at Itokawa are left out because no usable trajectory has been published (the Itokawa-relative trajectories in NASA's PDS jump by tens of metres to tens of kilometres and pass through the asteroid at the first touchdown). A scene marks the capsule release at 10:51 UTC, and the spacecraft carries the capsule until then (the capsule itself is not shown, as its trajectory is not available). The voyage's time since launch counts from the launch on 9 May 2003
- Added simple models of Ulysses and Hayabusa (the details are approximate) and cruise notes for both
- The event list now says that a spacecraft ending in Earth's atmosphere enters it rather than impacts it

## 2.76.15 (2026-12-07)

- Fixed the whole sky turning hazy grey once you were inside a comet's coma (for example while Deep Impact approached Comet Tempel 1). The coma is drawn as it looks from afar and brightened so that it is easy to see, so it now fades out between three times and once its radius and is not drawn inside it. A real coma's surface brightness is a few millionths of the nucleus's at 30,000 km from the nucleus and about a hundred-thousandth even at 500 km (an estimate), and in spacecraft images the sky around a nucleus is black

## 2.76.14 (2026-12-07)

- Five new spacecraft voyages: MESSENGER (into Mercury orbit on 18 March 2011 after six gravity assists at Earth, Venus and Mercury), Dawn (into orbit around Vesta on 16 July 2011 after a Mars flyby), NEAR Shoemaker (past asteroid Mathilde and into orbit around Eros on 14 February 2000), Stardust (past asteroid Annefrank and past the nucleus of Comet Wild 2 on 2 January 2004) and Deep Impact (its impactor hits Comet Tempel 1 on 4 July 2005, and 14 minutes later it passes about 500 km from the nucleus). Cruise notes are included
- New extended missions and legs that start at a set time: Stardust-NExT (from the Earth flyby that delivered the capsule to Comet Tempel 1 on 15 February 2011), Deep Impact's EPOXI (from an Earth flyby to Comet Hartley 2 on 4 November 2010), Dawn (leaving Vesta, into orbit around Ceres on 6 March 2015), NEAR Shoemaker (the landing on Eros on 12 February 2001) and MESSENGER (the impact on Mercury on 30 April 2015). Open them with `&leg=2`
- Added Deep Impact's impactor (its JPL Horizons trajectory relative to the comet; Horizons has no Sun-centered trajectory for it, so the comet's position is added). Until release (06:00 UTC on 3 July 2005) it is drawn attached to the flyby craft. The voyage follows the impactor in the release and impact scenes (05:44:33 UTC at 10.3 km/s; the trajectory data stops about 3 km short of the surface), then returns to the flyby craft for its pass by the nucleus
- New bodies: asteroids Mathilde, Eros and Annefrank and Comets Wild 2, Tempel 1 and Hartley 2 (orbits fitted to JPL Horizons positions around the time of the spacecraft visits, within 0.2°). Mathilde, Eros and the three comet nuclei have their real shapes (Thomas's shape model, a NAIF DSK and NASA PDS shape models). Annefrank has no shape model, so it is a sphere. The spin axes of Mathilde, Annefrank and Hartley 2 and the rotation period of Wild 2 are unknown here and use placeholders
- Spacecraft that landed on small bodies (Rosetta and NEAR Shoemaker) now stay where they came down after the mission ends, turning with the body (they used to disappear). The trajectories and the shape models are separate solutions that disagree by 50–150 m at the landing sites, so in the last segment the craft is kept from going below the surface, and after the data ends it keeps descending at its final speed until it reaches the surface
- Legs that end with a landing on or impact into a rocky body now find the end from the terrain heights as well as from shape models (MESSENGER's impact on Mercury, about a minute later than the real time because of the mismatch with the terrain). In the browser version the end is recomputed when the shape models and maps arrive later
- While a spacecraft orbits a body, its trajectory is now thinned out with two-body orbits filling in between the points (new orbiters only; MESSENGER's Mercury orbit needs about 8,000 points at 0.5 km, where cubic interpolation needed about 75,000 even at 2 km)
- A comet's coma now fades out near the nucleus (closer than twice the coma's radius it fades with the square of the distance ratio). Before, the whole sky turned hazy grey for a spacecraft passing close to a nucleus, whereas in spacecraft images the sky around a nucleus is black
- On the spacecraft page of the event list, the ends of MESSENGER and the impactor are shown as impacts. Arrivals at small bodies for NEAR Shoemaker and Dawn now use the published orbit insertion times (the rule based on the trajectory put them 1 to 15 days early). Comet flybys in voyages are titled "Flyby of comet ..."
- Fixed times on the exact second sometimes showing one second early (12:39:00 as 12:38:59)
- The browser version's font gains the characters used in the new captions

## 2.76.13 (2026-12-04)

- New spacecraft voyage legs that start at a set time: Galileo (end of mission: on 21 September 2003 it was steered into Jupiter so that it could never contaminate Europa, which may have a subsurface ocean), Cassini (Huygens lands on Titan: from the release on 25 December 2004 to the landing on 14 January 2005), Cassini (Grand Finale: the plunge into Saturn on 15 September 2017) and Rosetta (end of mission: the touchdown at Sais on the comet's nucleus on 30 September 2016). Open them with `&leg=2` or `&leg=3`
- Voyages now include scenes for released craft: Galileo's atmospheric probe being released (13 July 1995) and entering Jupiter (22:04 UTC on 7 December, at 47.6 km/s), and DART's LICIACube CubeSat being released (11 September 2022) and passing by Dimorphos about 3 minutes after the impact. The camera follows the released craft from shortly before its entry, landing or flyby
- Added Galileo's atmospheric probe and LICIACube (JPL Horizons trajectories and models). Until release they are drawn attached to Galileo and DART. The trajectories of a spacecraft and the craft it released are separate solutions that already differ at release (15 km for Galileo and its probe, 1 km for DART and LICIACube, about 1,000 km for Cassini and Huygens), so the released craft now starts at its parent's position and the difference fades out over 2 days, 0.1 days and 10 days
- The Galileo and Cassini trajectories are extended to the cloud tops (the 1-bar level) as a two-body orbit (an estimate: the last 2.5 minutes for Galileo and about 6 minutes for Cassini; Cassini's data runs to about 1,500 km above the cloud tops, just before its signal was lost). Galileo reaches the cloud tops at 18:57:19 UTC (NASA: 18:57:18). Rosetta's trajectory now runs to its touchdown (10:39:29 UTC; it used to end about 1.5 minutes early)
- Comet Churyumov-Gerasimenko's spin axis, rotation period (12.055 hours) and orientation now match ESA's SPICE attitude of the comet on 30 September 2016, when Rosetta came down (before, it used the period from before perihelion and the orientation did not match, so Rosetta stopped 1.2 km above the surface; the 2014-2015 orientation does not match because the period was different then)
- When voyage scenes come close together, the caption is for the nearest scene (Galileo's arrival and its probe's entry are 11 minutes apart)
- The browser version's font gains the characters used in the new captions

## 2.76.12 (2026-12-03)

- Martian sunrises and sunsets: when the Sun is low, a blue glow now spreads around it (Martian dust scatters blue light closer to the Sun's direction than other colors, as in the sunset Curiosity captured on 15 April 2015). After sunset the blue glow lingers above the horizon where the Sun went down. The rest of the sky dims while staying grayish brown (before, a pale bluish band ran all along the horizon). The daytime sky is almost unchanged (no blue glow when the Sun is higher than 30°)
- Longer Martian twilight: it now takes about an hour and a half after sunset to get dark instead of about 30 minutes (NASA: high dust scatters light around to the night side, so the glow lasts up to about two hours; estimated by using Earth's twilight brightness at 0.6 times the solar altitude). When stars come out and the twilight light on the ground follow this. The size and strength of the blue glow are estimates matched to the images
- The Sun's glare seen from inside an atmosphere now disappears when the Sun goes behind a mountain or a crater rim (it used to be decided by the spherical horizon, so a Sun set behind a hill still shone over it; the ground toward the Sun is checked out to about 1,000 km)
- The formulas for the sky, the haze over the ground and the Moon and other bodies seen through the air are now shared in one place (no visible change on Earth)

## 2.76.11 (2026-12-02)

- The time scale now has x0 and negative values: with `[` / `]` (D-pad up/down, << >> in the map), below x1 comes x0 (the bodies' clock stops; the ship moves as at x1; separate from pausing with P), and below that -x1 to -x31.6M (the bodies' clock runs backwards; the ship's acceleration and movement, the autopilot's engine choice and the real waiting time match the same positive scale). The display shows "x0 (time stopped)", "-x60 (1min/s)" and so on. Probe voyages still always run forwards
- R / <- (reverse) in the system map now flips the time scale between positive and negative (from x0 it goes to -x1), and time keeps running backwards after the map is closed (closing it used to cancel reverse). The map shows "-x10" instead of "reverse x10"
- Share links now carry the direction of time (`&td=-1` for negative, `&td=0` for x0; links without it work as before). The `--timescale` option also accepts negative values and 0
- The help screen (H) now says the time scale includes x0 and reverse, and P is described as "pause"
- Development: `tools/web_smoke.py` can press the R key

## 2.76.10 (2026-12-02)

- The description GitHub shows first is now in English: the English README is now `README.md` and the Japanese one `README.ja.md` (previously `README.md` was Japanese and `README.en.md` English). The packages also carry `README.md` and `README.ja.md`

## 2.76.9 (2026-12-02)

- When the settings file has no language (on first launch, for example), the program now starts in Japanese if the OS language is Japanese and in English otherwise (it used to start in Japanese). It checks the environment variables `LC_ALL` → `LC_MESSAGES` → `LANG` and uses the first one that is set; if none is set, Windows uses the display language and macOS the first preferred language in Language & Region. The browser version uses the first language in the browser's settings. Priority: command-line option or `lang=` in the URL > saved setting > OS or browser language. A language chosen with J or in the settings is saved and used as before
- The browser version's loading message now shows either Japanese or English, chosen by `lang=` in the URL > saved setting > browser language (without a choice it used to show both)
- BepiColombo: after 12:29 UTC on 3 September 2026 (ESA detected the separation on the ground at 12:41 UTC, minus the 11.5-minute signal delay), it is drawn without its transfer module (MTM) (it used to arrive at Mercury with the MTM still attached)
- BepiColombo's voyage tips now say that it entered Mercury orbit on 21 November 2026 (a software glitch cut the burn short, giving a 75-hour orbit instead of the planned 58 hours, but the two orbiters still part on 9-10 December as planned), and the MTM tip now says it was cast off on 3 September. The trajectory data is unchanged, since JPL Horizons (updated 23 November) still has the planned 58-hour orbit

## 2.76.8 (2026-12-01)

- Small bodies in resonance with Jupiter and Neptune are now picked by the resonant angle at the epoch of their data as well as by semi-major axis (chosen when the data is built and stored in the upper 4 bits of the type; the app only reads it). The angle ranges are where the distribution at the epoch empties outside the group: the Hildas within ±100° of the center (2,831), Neptune's Trojans within ±40° of L4 and L5 (39), the Plutinos within ±120° of 180° (570). Jupiter's Trojans keep JPL's classification (16,419). Non-resonant objects inside the semi-major axis ranges (37 Hildas, 11 Neptune Trojans, 28 Plutinos) went back to the mean motion from their semi-major axis
- The 2:1 and 5:2 groups with Neptune treated as resonant in 2.76.7 (314 objects) show no bias in the resonant angle at the epoch beyond chance, so resonant members cannot be picked out; they went back to the mean motion from their semi-major axis. `assets/asteroids.bin` was rebuilt from the same data
- Development: in `tools/run_checks.py`, a body whose warp run occasionally times out while running in parallel is now retried alone after the others finish (a second timeout fails; the retried bodies are listed in the result)

## 2.76.7 (2026-12-01)

- Apollo 15 splashdown: one of the three main parachutes, after opening normally, collapsed at about 1,825 m (6,000 ft) and the capsule came down on two (NASA's reports; until now all three stayed open to splashdown). No record of the time was found, so it is when this trajectory passes that altitude (295:07:58 after launch). The failed canopy narrows over 2 s and hangs by the bundle of risers (how it collapses and its shape are estimated). The parachutes released at splashdown that fall onto the sea are also two open and one collapsed. The Apollo 15 splashdown image in the README was retaken
- Trans-Neptunian objects in resonance with Neptune (Neptune's Trojans 1:1, the Plutinos 3:2, 2:1 and 5:2, picked by semi-major axis) now also advance at the resonant mean motion (1, 2/3, 1/2 and 2/5 of Neptune's), as Jupiter's Trojans did in 2.76.6. Thousands of years from today the groups spread around their orbits (the clustering of the Plutinos' resonant angle, as the fullest 30° bin over the mean, fell from 2.3 in 2026 to 1.26 around 3000 BC). Non-resonant objects inside those ranges change their mean motion by less than 1%. `assets/asteroids.bin` was rebuilt from the same data
- Development: the browser smoke test (`tools/web_smoke.py`) can draw with this computer's GPU when the environment variable `WEB_SMOKE_GPU=1` is set (with the default software renderer, SwiftShader, scenes near the ground such as splashdowns and launches take tens of seconds per frame and cannot be captured). It also prints which WebGL renderer is in use

## 2.76.6 (2026-12-01)

- Jupiter's Trojans and the Hildas spread evenly around their orbits the further the date was from today (for the Trojans, the share more than 30° from the points 60° ahead of and behind Jupiter was 2% in 2026, 45% in 2100 and 66% in 1600 and 2500). Asteroids advanced at the mean motion from their osculating semi-major axis, but in a resonant group that axis swings with the libration, so each object drifted away from its place relative to Jupiter. The Trojans now advance at Jupiter's mean motion and the Hildas at 3/2 of it, from the epoch of their data (the libration is not modeled). `assets/asteroids.bin` was rebuilt from the same data (only the mean anomalies of these two groups changed)

## 2.76.5 (2026-12-01)

- Apollo splashdown: the main parachutes vanished the moment they were released. As with Artemis in 2.76.4, they now fall over downwind, pivoting on the top of the command module, reach the sea in 12 s and collapse onto the surface over 10 s (how they fall and collapse is estimated; one of Apollo 15's three mains failed before splashdown, but the model still shows three open). The fall angle is set from the pivot's height above the sea so that the middle of the canopies ends at sea level
- Apollo and Artemis splashdown: while the parachutes fall, the camera now looks downwind (it used to look from the sunlit side, so parachutes falling toward the camera could be hidden behind the caption panel at the bottom). The camera also no longer moves in closer than the normal view (to about a third of the distance) and back out, nor in and out once in the first second after splashdown

## 2.76.4 (2026-11-30)

- Artemis splashdown: the main parachutes vanished the moment they were released, so the command module shrank to about 6 pixels in a single frame and the camera then zoomed back in. The released mains now fall over toward the side they were drifting before splashdown (downwind), pivoting on the top of the command module, reach the sea in 12 s and collapse onto the surface over 10 s (how they fall and collapse is estimated). Over the same 15 s the camera moves in from framing the parachutes to framing the command module

## 2.76.3 (2026-11-30)

- Web version: while following the Apollo and Artemis programs, the Moon's detailed elevation is now fetched ahead of time on the way to the Moon (20,000 km from Earth). The detailed elevation for one pole is also fetched in advance once within 40 lunar radii (about 70,000 km): the side of the closest approach over the next two days. Previously, fetching began only within 8 lunar radii, so the lunar terrain stayed coarse for the 10-20 s until the data arrived (a link that opens a scene already near the Moon is unchanged)

## 2.76.2 (2026-11-30)

- While following the Apollo and Artemis programs, only the planets' orbits are drawn among the bodies orbiting the Sun (satellite and probe lines have been hidden since 2.76.0). In scenes such as the far-side lunar pass, dozens of asteroid and comet orbits converging toward the Sun crossed behind the Moon and the spacecraft
- Fixed the spacecraft turning up to 12° in a single frame when passing near Earth or the Moon at high time rates (Artemis I leaving the Moon and before returning to Earth, at 2,400-9,200x). Time now slows automatically, from how fast the spacecraft's attitude turns, so that it turns at most 60° per second on screen (the attitude itself is unchanged; this also applies to Apollo)
- README: retook the images of the Artemis II proximity operations and far-side lunar pass

## 2.76.1 (2026-11-29)

- Fixed the camera at Artemis separations. Before a separation, the parts' positions were computed hundreds of kilometers off (by Earth's orbital motion), so the vehicle left the screen for about 1.5 s at core stage separation and the camera jumped when Orion left the upper stage and at service module separation. The size of the two-craft view now also joins the normal views before and after
- The camera no longer turns up to 10° in a single frame when returning from a separation view
- The 10-20x zooms when the parachutes open and when they disappear at splashdown are now smooth, at most 2x per second
- Artemis II proximity operations: fixed a 7° attitude jump when Orion starts turning around (it now holds its attitude after separating), and the two craft, which looked small for 70 minutes, are now framed to fit
- Fixed the vehicle's attitude during ascent. The "distance traveled" in the SLS Reference Guide table was treated as ground distance, so the nose stayed at 45° from 20 to 50 s after liftoff, and between 55 and 71 s it swung back and forth while the speed dipped. The table gives the distance flown along the path, so the ascent is rebuilt from the climb angles given by path length and altitude (pitching over steadily from vertical; altitudes pass the table and speeds are within 5%)
- README: retook the images of the Artemis II launch and proximity operations

## 2.76.0 (2026-11-29)

- Added the Artemis program. On the new "Artemis program" page of the event list (K), separate from the Apollo page, pick a flight to follow Orion from liftoff to splashdown: Artemis I (2022, uncrewed, to a distant retrograde orbit around the Moon) and Artemis II (2026, four astronauts around the far side of the Moon and back), with 20 and 25 captioned scenes. The URL is `?artemis=2&scene=<number>`
- For most of each flight the trajectory is NASA's as-flown navigation data (JPL Horizons). The jumps where orbit determinations meet (up to about 25 km) and the interpolation ripples around burns are smoothed by recomputing the path with the gravity of Earth, the Moon and the Sun through clean positions (the resulting burn velocity changes mostly agree with published values within 2%). The launch and upper-stage burns are reconstructed from the SLS Reference Guide, JANNAF 2024 and Mehta et al. 2024, and entry from the equations of motion: a skip entry with the values in NASA's paper (AAS 24-174) for Artemis I, and to a splashdown point at the published distance for Artemis II (with estimates; `tools/make_artemis_assets.py`)
- The vehicles (SLS, the ICPS upper stage, Orion, parachutes) are drawn, along with the separation of the boosters, fairings, launch abort system, core stage, upper stage and service module, and Artemis II's roughly 70-minute proximity operations demonstration with the upper stage (dimensions from the SLS and Orion Reference Guides; details of shape and color, separation speeds and most times and distances of the demonstration are estimates)
- While following an Apollo or Artemis flight, the orbit lines of Earth satellites and the tracks of other spacecraft are no longer drawn (in the 2026 scenes dozens of lines crossed behind the spacecraft)
- With two new bodies, the indices of the bodies after them shifted by two (Proxima Centauri is now 104, Altair 128)
- README: added an Artemis program section and images (the Artemis II launch, the proximity operations demonstration, the far side of the Moon, and Artemis I over the lunar far side)

## 2.75.3 (2026-11-29)

- The glow of a star flattened by fast rotation (Altair) now spreads from the star's apparent edge (an ellipse) (since 2.74.0). Before, it spread from a circle of the equatorial radius, leaving a black crescent between the star's edge and the glow on the polar sides
- Altair's spin axis now points the way interferometry found (50.65° from the line of sight, position angle 301.13° east of north; Bouchaud et al. 2020, A&A 633, A78). Before, it pointed to the celestial north pole. The sense of rotation (whether the visible pole is the north or south pole) is unknown, so the visible pole is taken as north
- Altair's equatorial radius is now 2.008 solar radii instead of 1.84, and its flattening 0.220 instead of 0.197 (same paper; the mass and rotation period already came from it). The old 1.84 was used as the equatorial radius but was smaller than the observed one (about 2.0 solar radii)
- The luminosity of a flattened star (used for the habitable zone) now uses the radius of a sphere with the same surface area (Altair: 10.1 times the Sun, close to the paper's 10.6)
- The README image of Altair was retaken

## 2.75.2 (2026-11-28)

- Fixed the glare of a Sun that has set behind the horizon being drawn over the ground and sea (since 2.75.1). From inside the atmosphere, the glare now weakens with the fraction of the disk above the horizon, comparing the Sun's altitude with the dip of the horizon at the camera's height. Before, occlusion was tested against a sphere of the equatorial radius, so on the ground at mid latitudes (a few km inside that sphere) the horizon was not counted
- The README images of the sunset, the sunset over the sea and the Martian daytime sky were retaken

## 2.75.1 (2026-11-28)

- Fixed solar eclipses seen from the ground. The Sun's glare seen from inside the atmosphere is now drawn over the 3D scene, including the Moon (glare forms in the eye or lens). Before, the Moon's disk (the color of the sky) showed as a round hole in the glare before and after the eclipse
- The glare of the eclipsed Sun now weakens with the logarithm of the visible fraction (90% left at half coverage, half left at 99%, gone just before totality). Before, it vanished as soon as the Moon covered the Sun's center, leaving only a thin crescent
- The sky during an eclipse also dims with the logarithm of the visible fraction (almost unchanged at half coverage; at totality about 1/100,000 of daylight, a deep blue like twilight with the Sun 9° below the horizon). Before, it darkened a lot from half coverage and was pitch black at totality. The faintest visible magnitude follows the same brightness
- The glare of a partly hidden Sun, such as one setting behind the horizon, weakens with the hidden fraction (before, it vanished once the center was hidden)
- The README images of the 2027 total solar eclipse from the ground, the 1919 eclipse, the sunset, the sunset over the sea and the Martian daytime sky were retaken

## 2.75.0 (2026-11-28)

- The Moon in the night sky seen from inside the atmosphere is brighter. The eye adapts to the dark, so the darker the sky, the more it is lifted (about 2.7 times in dark areas, easing to 1 in bright ones, without blowing out to white; the maria stay visible). In 2.74.0 it had the brightness of a daytime view and the full Moon looked grey
- Planets and similar bodies are drawn as points whose size and intensity follow their magnitude (Mallama & Hilton 2018), like stars; those brighter than magnitude -1.5, such as Venus and Jupiter, have a glow, and inside an atmosphere they dim and redden toward the horizon. Before, they were points of one size regardless of brightness, and the morning star Venus could not be told from the stars around it
- The faintest magnitude the eye can see now follows the brightness of the sky (rough zenith values by solar altitude: about 500 cd/m² at sunset, 3 at the end of civil twilight, 0.01 at the end of nautical twilight, 0.0003 at the end of astronomical twilight), and stars, planets, the Milky Way and supernovae fainter than that are hidden (-3.2 at sunset, 0.3 at the end of civil twilight, 3.5 at the end of nautical twilight, 8.5 at night as before, -4 in daytime). In twilight the brightest stars come out first, Venus shows even in bright twilight and in the daytime sky, and during a total solar eclipse the sky darkens enough to show bright planets and stars. Before, all stars faded together with the sky brightness
- The brightness of the twilight sky now follows the logarithm of the rough sky brightness (the eye responds to ratios). Before, the sky was almost black once the Sun was more than 10° below the horizon. The sky with the Sun above the horizon is unchanged
- The README images of the 2027 total solar eclipse from the ground, the supernova of 1054 and Galileo in 1610 were retaken, and the README's sky section describes the visible magnitude and how planets shine

## 2.74.0 (2026-11-28)

- The Sun's surface now has the color seen from space (a 5,772 K blackbody, a slightly warm white) instead of the orange seen from the ground. Sun-like stars and red dwarfs also get the blackbody color of their temperature
- Limb darkening now depends on color (grey-atmosphere approximation): the limb is 33% of the center at 550 nm (observed 30%), darker in blue, so the limb looks reddish
- Granulation is now cellular (bright granules with thin dark lanes, about 1,300 km across, 10% standard deviation in brightness) and appears only once it can be resolved, so it is invisible from 1 AU. Before, blotches about 1/45 of the radius covered the disk with ±45% contrast. The supergranulation pattern, which is not visible in white light, is gone
- Sunspot umbrae (about 4,000 K) and penumbrae (about 5,450 K) now have the brightness ratio of those blackbodies to the 5,772 K surface, with radial filaments in the penumbra. Faculae are at most 20% brighter and gather at the sunspot latitudes
- The glow around the Sun is nearly white and grows with brightness; when very bright it is blown out to white just outside the disk, so the small Sun seen from near Earth stands out. When the disk looks large, the glow fades outward from its edge
- The Moon and the Sun seen from inside an atmosphere are dimmed and reddened by the air along the line of sight (airmass from Kasten & Young 1989), so a rising Moon is dim orange and a low Sun is orange. The sunlight scattered by the air in front (the brightness of the sky in that direction) adds to the Moon, so the daytime Moon looks pale with its dark side the color of the sky; before, the dark side showed up black against the blue sky. The Sun's disk seen from inside an atmosphere is blown out to white (an annular eclipse ring shines white too)
- A bright Moon seen from inside an atmosphere has a faint glow around it (Moon brightness from its phase angle; none in the daytime sky or during a lunar eclipse)
- New startup option `--face-body` (face a given body from the surface; for checking the view)
- The README images of the sunset, the sunset over the sea, the Martian daytime sky, the 2032 transit of Mercury, the flare on Proxima Centauri and the ground of Proxima Centauri b were retaken, and the README describes the Sun's surface and the Moon and Sun seen from inside the atmosphere

## 2.73.1 (2026-11-28)

- In the browser version, the finer elevation under the camera (Earth, Moon, Mars) is no longer built all at once; each frame builds 6 ms of it, or a quarter of the previous frame's time if that is longer. Until now the screen stopped while it was built (near the poles of Mars, the same work takes about 0.4 s on desktop). Until it is ready, the current window or the global elevation is used, and when it is put to use a ship near the surface (below 100 km) keeps its height above the ground. The result is the same as before. The desktop versions are unchanged

## 2.73.0 (2026-11-27)

- In the browser version, the finer elevation and the regional elevation of the Moon and Mars are no longer part of the background loading after startup; they are fetched when you come within 8 radii of that body. The data loaded in the background after startup drops from about 175 MB to about 67 MB, and in a local test everything arrived in 11.3 s instead of 22.5 s. The desktop versions still load everything at startup
- The log now says when the finer elevation is put to use, with its spacing and the body
- The browser test in the release workflow now also opens pages above the Moon's south pole and Mars's north pole. It checks the log for the finer, regional and polar elevations being put to use, and fails if they do not appear
- The README gives the spacing of the Mars finer elevation as about 1.85 km instead of about 3.7 km, matching the actual data (32 pixels per degree)

## 2.72.1 (2026-11-27)

- The desktop versions (Linux, Windows, macOS) load the polar elevations of the Moon and Mars at startup again, as in 2.71.0 (they are decoded on another thread, so startup is not delayed). In 2.72.0 the desktop versions also waited until you came near that body, so for about 0.3 s after a warp the area near the pole kept the coarser elevation. Loading on approach remains for the browser version only

## 2.72.0 (2026-11-27)

- Added finer elevation for the Moon's north pole (poleward of 85° N), as for the south pole: the LRO LOLA polar elevation from the NASA PDS (LDEM_85N_40M, 40 m per pixel) reduced to 80 m (assets/moon_north.bin, 9.3 MB)
- Added finer elevation for both poles of Mars (poleward of 80°): the MGS MOLA polar elevations from the NASA PDS (MEGT_S_512_1 and MEGT_N_512_1, polar stereographic, 512 pixels per degree = about 115 m) reduced to about 460 m (assets/mars_south.bin and mars_north.bin, 7.3 MB together). Until now it was about 1.85 km per pixel. MOLA measurements fall in only 10 to 40% of the cells of the 115 m grid but in more than 90% of the 460 m cells between 80° and 87°, so this spacing was chosen. The spacecraft's orbit did not reach within 3° of the poles, so poleward of 87° is mostly interpolated
- The polar elevations are now loaded not at startup but when you come within 8 body radii of that body, on that pole's hemisphere. The browser version downloads them then and decodes them about 6 ms per frame (the screen does not stop). In 2.71.0 the browser version also loaded the Moon's south pole data (9.4 MB) in the background at startup, so "Loading maps" stayed on screen longer. When the data arrives and the ground height changes, a ship near the surface keeps its height above the ground (it does not float or sink right after landing)
- Merged the tool into tools/make_polar_detail.py (the four poles of the Moon and Mars; replaces tools/make_moon_south.py)
- The browser version now logs how many seconds after the page opened all the background data had arrived, and how long the data loaded on approach took to arrive after it was requested. tools/web_smoke.py shows them on its result lines and fails if any data could not be downloaded
- The README said the browser version loads about 126 MB in the background; corrected to the actual 175 MB

## 2.71.0 (2026-11-27)

- Added finer elevation for the Moon's south pole (poleward of 85° S): the LRO LOLA polar elevation from the NASA PDS (LDEM_85S_40M, polar stereographic, 40 m per pixel) reduced to 80 m (assets/moon_south.bin, 9.4 MB; tools/make_moon_south.py). Until now it was about 1.9 km per pixel, and the rims of craters such as Shackleton were blurred. It is used for the terrain heights, shadows and shading and for collision and altitude, blended in over 5 km at its edges. It is decoded on another thread so startup is not delayed
- Rebuilding the fine elevation window (about 0.1 s, 0.2 to 0.4 s when switching to the polar window at 69° on the Moon or 80° on Mars) froze the screen. It is now rebuilt on another thread while the current window stays in use (the browser version and screenshots still build it on the spot)
- Warping to the Hubble Space Telescope could attach the ship to the ISS passing nearby, so Hubble drifted out of view. Spacecraft all have a 2,000 km range, and among equal ranges the lowest-numbered one was chosen; now the nearest one is

## 2.70.12 (2026-11-27)

- The ground's shading was flat near the poles (poleward of 87°). Elevation gradients were taken from longitude and latitude differences, dividing the east-west slope by cos(latitude), so near the poles that slope was held down. Poleward of 84° they are now taken from differences along two directions on the surface (sampling the reduced image that matches the offset). Between 84° and 87° both ways give nearly the same result, so there is no seam
- Replaced the remaining asin in the shaders with atan (the extent of Pluto's Sputnik Planitia, the latitude of gas giant patterns, storm belts and the small map at the lower left; as in 2.70.10, asin is inaccurate near the poles)
- Added a low flight at 70° S on the Moon to the release checks (tools/run_checks.py). It looks for frames whose lower part is more than 30% dark (sky showing where the ground vanished); with 2.70.9 it finds such frames

## 2.70.11 (2026-11-27)

- Near the Moon's south pole the ground dropped like a valley, and crossing the pole the terrain folded. The fine elevation around the ship is blended into the global elevation over 64 pixels from its edges (about 120 km on the Moon), and this was also done at the edge on the pole side, which is the end of the global data, so closer to the pole the coarse global elevation took over. That edge is no longer blended. The row nearest the pole also held different values by longitude, so the pole had a different height in each direction; it is now the average around the whole circle (the height of the pole)

## 2.70.10 (2026-11-27)

- Flying near the poles, as at the Moon's south pole, the ground turned into jagged faces and rippled. Near the poles a pixel of the elevation map is only a few meters wide in longitude on the ground (at 89.9° S; about 1.9 km in latitude), and the terrain mesh vertices picked up that fine relief only here and there. Each row of the elevation map is now averaged in longitude over the width of one latitude pixel, so both directions have the same resolution (Earth is excluded, since its values encode land and sea). Near the poles (poleward of 69° on the Moon, 80° on Mars) the fine elevation around the ship now covers all 360° of longitude; covering 128° (the Moon) left more than half of the surroundings near the pole on the coarse global elevation
- The terrain was drawn shifted north or south of the map and of the CPU heights (collision, altitude, lander positions). The shaders computed map latitude with asin, and the GPU's asin approximation (checked on an Intel GPU) was off by 0.3 to 1.3 km at 28° N and about 660 m at 70° S on the Moon; near the poles float rounding alone gives tens of meters. Latitude is now computed with atan. Where the drawn ground was above the CPU surface, flying low clipped the ground right in front and showed the sky
- Retook the README image of the Everest massif from 32 km south of Everest, since its camera had been placed for the shifted terrain. Also retook the Apollo 15 landing, the Moon's terrain, the hazy horizon and the sky crane

## 2.70.9 (2026-11-26)

- Stopped on the Moon's surface with time sped up, the ground slid away (about 0.7 km a day, about 40 km a month). Near the surface a stopped ship turns with the body's rotation, but only the change of the rotation angle was applied, not the change of the spin axis direction from the Moon's libration. The ship now keeps its body-fixed position and heading using the body's axes before and after each time step (Earth's precession is included too)

## 2.70.8 (2026-11-26)

- Retook the README images of the lunar module undocking, the Apollo 15 spacewalk and the total lunar eclipse with the Moon's look as changed in 2.70.6 and 2.70.7. The eclipse is taken with the display hidden, since body names overlapped the Moon. Added the three shots to the retake tool (tools/retake_gallery.py)

## 2.70.7 (2026-11-26)

- The Moon's map colors are no longer raised to the power 1.3 to exaggerate their contrast, and are drawn with the contrast of NASA's map (the LROC WAC Hapke-normalized mosaic, adjusted to match human vision). The map's highlands are already about twice as bright as its maria. The maria become about 20% brighter. The Moon's average brightness, and the crater density that differs between maria and highlands, are unchanged
- Retook the README images of the Moon's near side, the Moon's terrain and the Apollo 15 landing, and the three Mars images (taken before 2.70.5). Added the Moon's near side to the retake tool (tools/retake_gallery.py)

## 2.70.6 (2026-11-26)

- The Moon's relief shading is no longer exaggerated 1.5 times and follows the real slopes (as Earth's has since 2.70.5). Mountain slopes under a low Sun are shaded more softly
- Ice sheet several hundred meters above sea level along the Antarctic coast was drawn as sea (about 6,400 texels). Where the coastline of the surface image (Blue Marble) lies up to about 20 km inland of the elevation data (ETOPO), as at Prydz Bay, the ice sheet was painted in sea colors. South of 60° S, nothing more than 50 m above sea level is water, and the sea-colored parts are filled with the colors of the surrounding ice. Slightly darker blue bare ice that had become water is now land too
- Mars's ground close up was darker than its map colors where rocks are common (up to about 1.6%) and on the floors of worn craters (about 0.2%). The average share of the surface covered by dark boulders and sand-filled floors is now compensated
- Retook the README images of the Moon's terrain and the Apollo 15 landing

## 2.70.5 (2026-11-25)

- Earth's relief shading is no longer exaggerated 2.5 times and follows the real slopes. The terrain near the ground is built at its true height, but its shading used slopes 2.5 times steeper, so the shapes and the shading did not match. Mountain ranges seen from space are shaded more softly. With the Sun low, more mountain slopes face away from it and look darker than before (the Moon's 1.5 times shading exaggeration is unchanged)
- Mars's dune fields were drawn at 0.85 times their map colors, even from afar. The dune field map is coarser than the color map, so the darkness of the sand, already in the map colors, was counted twice
- Mars's ground was up to about 4% too bright from afar. The correction for the dark sand drifts finer than the map stayed on even when the drifts were too small to see
- Retook the README image of the Everest massif

## 2.70.4 (2026-11-25)

- Fixed patches of water drawn on the Antarctic ice sheet. Bare ice where the wind has blown the snow away (bright bluish ice in the surface image) was taken for water. Bright blue above sea level no longer counts as water (about 110,000 texels in Antarctica and about 2,000 on glaciers in Greenland, Patagonia, Alaska and elsewhere become land; frozen lakes are dark and stay water). A little sea-colored area remains along the Antarctic coast, where the ice sheet elevations and the coastline in the surface image do not line up
- Earth's forests were drawn darker than their map colors (0.6 times from afar and about 0.8 times on average up close). The shading of the bumpy canopy counted again the shadows already in the map colors. The light and dark of the canopy stay, and the average brightness now matches the map. Mountain areas such as Japan's look less navy blue through the haze from above
- Retook the README images of the Alps from above and of the hazy horizon from 10 km up

## 2.70.3 (2026-11-25)

- Dry land below sea level on Earth was drawn as sea (the Qattara Depression at -133 m, the Danakil Depression, the Turpan Depression, Death Valley, the Jordan Valley, the depressions in Argentina and so on). Land below sea level that is not connected to the ocean now counts as land where the surface image shows sand or rock. Lakes that look like water, such as the Dead Sea and the Salton Sea, stay water (their shapes are also closer to the real ones). Areas connected to the ocean are unchanged. The elevation data cannot hold land below 0 m, so the depressions are drawn as flat land at 0 m. The salt ponds south of the Dead Sea, pale blue-green in the 2004 surface image, are mostly land
- Retook the README image of the hazy horizon from 10 km up with the current version

## 2.70.2 (2026-11-24)

- In the browser version, a page error was raised when the browser refused to capture the mouse (for example right after releasing it). It is now ignored; clicking again captures the mouse as before (behavior is unchanged)

## 2.70.1 (2026-11-24)

- The browser version's loading bar now keeps moving while it gets ready after the data arrives (unpacking Earth's images and so on). The bar used to reach the end with the download alone and seemed stuck until the first frame. The download now fills 40% of the bar and getting ready the rest, and the loading screen goes away after the first frame is drawn
- The browser version starts faster. The browser unpacks Earth's color image alongside the other preparation (it looks the same), and maps that arrive during startup are added after the first frame. In local measurements, the time from the data arriving to the first frame went from 4.0 s to 3.7 s (from 11.9 s to 10.7 s with the CPU slowed 4×)
- Made drawing the nebula and galaxy images and reading the elevations of Earth and other bodies lighter (same results; the desktop version also starts a little faster)

## 2.70.0 (2026-11-24)

- Fixed Earth's coastlines. Land and sea were decided from elevations sampled every 5 arc-minutes (about 9 km), and shallow sea that did not look like water in the surface image counted as land, so most of the Seto Inland Sea was land and Shikoku and Kyushu looked joined to Honshu (inland seas such as the Seto Inland Sea and Tokyo Bay are nearly black in the surface image). Land and sea are now decided from ETOPO 2022 at 60 arc-seconds (about 1.85 km), and the coastline follows the share of land in each texel. Dark areas no longer count as land even when shallow (the Dutch polders and the lowlands north of the Caspian stay land). Coasts such as Denmark, the Aegean, the Philippines and the Canadian Arctic islands are also finer
- Earth's surface colors and elevation and coastline image are now 8192×4096 (from 4096×2048; the cloud and season images are unchanged). The Akashi Strait opens, and Awaji and Shodoshima stand apart. The Kanmon Strait (about 0.6 km) and the Naruto Strait (about 1.3 km) are too narrow and stay closed. The executable grows by about 11 MB, the browser version's startup data from 10.5 MB to 20.8 MB, and startup takes about 0.8 s longer (drawing speed is unchanged)
- Retook the README images of daytime Earth above Japan and Europe at night

## 2.69.3 (2026-11-24)

- Fixed the images in the README galleries on GitHub being of unequal size side by side (Earth and the Moon and others; the column with longer captions was wider). Each column now takes half the width

## 2.69.2 (2026-11-24)

- Dropped the per-kind planet shaders (2.68.0): all bodies are drawn with one shader again, as up to 2.67.0. Drawing paused while the shader for each newly approached kind of body was built (on every warp; about 2 s without the driver's saved copy). In exchange for no more pauses, Pluto near the ground takes about 2.1 times and Mars about 1.16 times as long to draw as in 2.69.1 (Intel UHD; Earth and the Moon are about the same)
- Fixed time acceleration being slow near Mars, Earth and the Moon (at the warp point of Mars at 100 days/s a frame took about 0.12 s). The window of finer elevations below the ship was rebuilt whenever the point below moved. The window is now used only below the height at which one pixel of the global elevations looks larger than 2 pixels on screen (above that the finer elevations cannot be told apart on screen)
- Fixed stars and planet dots showing through the daytime sky of Mars (the thin Martian air gives a pale sky). Stars and planet dots fade with the brightness of the daytime sky (as nebulae and stars of other systems already did). On Earth, stars are also harder to see while the sky is still bright just after sunset
- Retook the Mars daytime sky and Pacific dusk images in the README

## 2.69.1 (2026-11-23)

- Fixed mountain summits rippling in flight over Earth's regions with finer elevations (about 90 m) such as famous mountains. The procedural slopes finer than the data stayed tuned for the 1 arc-minute data inside those regions too (from a 2 km wavelength, up to nearly 1 km high on steep ground), which raised spires that are not really there, and their shape changed with the vertex spacing as you flew. Inside the regions only slopes finer than their data are added now (to the terrain heights, the shading and the altitude and collisions), so the summits take the shape of the data. Drawing speed is unchanged
- Retook the Everest image in the README

## 2.69.0 (2026-11-23)

- A few regions such as famous mountains now use still finer elevations near the ground (for the terrain grid heights, shading, terrain shadows, altitude and collisions, blended in at the edges of each region). On Earth: around Everest, Fuji, Mont Blanc and the Matterhorn, Kilimanjaro and Denali (Copernicus DEM GLO-90, about 90 m); on the Moon: Mons Hadley and the Apennines at the Apollo 15 site, Mons Huygens and Mons Ampère, Taurus-Littrow at the Apollo 17 site, and Tycho (SLDEM2015, about 60 m); on Mars: Olympus Mons and the Tharsis Montes (the USGS MOLA/HRSC blended elevations, about 206 m). The Olympus Mons scarp now shows its real gullies and ledges (at the previous 1.85 km per pixel, 60% of the slopes steeper than 25° were smoothed away). The data is in assets/earth_patches.bin, moon_patches.bin and mars_patches.bin (42.5 MB in all; tools/make_detail_patches.py). Drawing speed is unchanged
- Fixed the haze over distant ground seen from inside an atmosphere. Distant slopes got both the ground's light and the sky's light, so they came out brighter than the horizon sky and washed out to bluish white (for example the Martian volcanoes seen from the ground). The ground color is now mixed with the sky color in that direction by the fraction of light that gets through
- Retook the README images that show the ground (Everest, Mons Hadley on the Moon, the Apollo 15 landing, the Martian ground and sky and others). tools/bench_render.py has a scene below the Olympus Mons scarp

## 2.68.1 (2026-11-23)

- The log now shows how long each per-kind shader took to build (`SHADER: planet variant (...) built in N ms`; this is how long drawing pauses the first time you come close. On Intel UHD it is about 1 s without the driver's saved copy and about 50 ms with it)

## 2.68.0 (2026-11-23)

- Bodies that look large on screen are drawn with a shader cut down to their kind (the shader holding every kind of surface was so large that it ran short of registers and spilled values). On Intel UHD, near the surface Pluto is about 30% and Mars about 10% faster than in 2.67.0 (others are unchanged). Each cut-down shader is built the first time you come close to that kind of body
- Added tools/bench_render.py, which compares drawing speed in fixed scenes with a previous build
- The README gallery shows Triton's cantaloupe terrain

## 2.67.0 (2026-11-23)

- Triton's cantaloupe terrain (300° E to 30° E, from the equator to the northern edge of the imaged area) is shaded with rounded dimples about 35 km across and the ridges between them (about 500 m deep, from the 300–600 m of Schenk et al. 2021; estimated from Voyager images and uncertain; best seen when the Sun is low). Near the surface of Pluto, drawing is about 4% slower (on Intel UHD; the planet shader is large and runs short of registers, so more values are spilled)
- Fixed the browser check (tools/web_smoke.py) sometimes missing screenshots of heavy scenes. Giving up a wait in the middle of a large screenshot lost track of where the following messages began. The waits are now counted from startup, and missing screenshots count as a failure

## 2.66.0 (2026-11-23)

- Fixed the troughs of Sputnik Planitia on Pluto breaking into offset steps when seen at a slant. The troughs now follow the distance to the edges of the cells (so their width is even), and their corners are smooth where they meet
- Drawing the ridges and grooves of Europa, Ganymede and Enceladus and the troughs of Sputnik Planitia is lighter (on Intel UHD, near the surface Europa is about 10% and Pluto about 5% faster than in 2.65.0; Pluto is still about 20% slower than in 2.64.0)
- The fine Mars elevation data is split into two files (assets/mars_detail.bin and mars_detail2.bin) to stay well below GitHub's per-file size limit (the contents are the same)
- The README gallery shows Europa's double ridges and the cells of Sputnik Planitia

## 2.65.0 (2026-11-22)

- The number of small craters finer than the map on the mapped moons and Pluto now follows the age of their surfaces: none on Io, 3% of the lunar highlands on Europa, 2% on Titan, 8% on Triton, none in the south polar terrain of Enceladus (south of 55° S) or in Sputnik Planitia on Pluto, and about half as many on the bright grooved terrain of Ganymede as on its dark regions. Callisto's craters are worn and shallow like those on Mars, the smaller the fewer. The heights of the terrain grid (altitude and collisions) use the same formula (the values are estimates from crater counts)
- The moons and Pluto get shaded relief finer than the map: crisscrossing double ridges on Europa (fewer in chaos terrain), ridges and grooves on the bright terrain of Ganymede (spaced about 8 km and 1.5 km), ridges and grooves in the south polar terrain of Enceladus, and troughs between the convection cells (about 25 km across) of Sputnik Planitia (sizes and heights are estimates from spacecraft images). Drawing near the surface of Pluto and Europa is 20–30% slower

## 2.64.0 (2026-11-22)

- Martian cliffs (the walls of Valles Marineris, crater walls and so on, where the slope of the fine elevations rises past 7° to 19°) are now rock faces instead of gentle hills. They get layered steps every 250 m of elevation (30% flat ledges, 70% steep faces up to about 2.1 times the slope of the data) and ridges and gullies in proportion to the slope (about ±570 m at a slope of 0.5). The heights of the terrain grid (altitude and collisions) use the same formula, and the elevation data itself is unchanged (the values are estimates from the look of images)
- Martian cliffs show bare rock: no craters or dust, more boulders, and 0.9 times the brightness with bands of ±12% from layer to layer

## 2.63.0 (2026-11-21)

- The fine elevations around the camera on Mars now come from the USGS MOLA and HRSC blended elevations (Fergason et al. 2018, 200 m per pixel at the source) averaged down to 32 pixels per degree (about 1.85 km) instead of MOLA at 16 pixels per degree (about 3.7 km), so canyon walls and mountains keep their shape (`assets/mars_detail.bin` 14.8 to 57.0 MB; on average +0.6 m from the old data)
- The small procedural craters on Mars are now filled and worn by dust and sand: most are shallow and degraded (down to 0.3 times the depth of a fresh one, with flat floors and low rims), about a quarter are fresh bowls, and the smaller they are the fewer there are (0.8 times per size step). The heights of the terrain grid (altitude and collisions) use the same formula
- The Martian ground gets brightness variations finer than the map (about 5 km per pixel): patches of dark sand gathering in hollows, dark floors of filled craters, and dark boulders and dune sand. Dusty ground stays uniform, and the mean brightness of each map pixel is unchanged (the fractions and strengths are estimates from the look of images)

## 2.62.0 (2026-11-21)

- Place names on Earth now appear everywhere, not only within city areas: the city or a summit (mountains from Natural Earth Elevation Points, within 5 km; some summits are a few km off), the regions around you (mountain ranges, deserts, plateaus, islands, peninsulas and so on from Physical Labels; the smallest and the next one at least 1.5 times larger that contains it) and the country (1:50m Admin 0 Countries) or the sea (oceans, seas, bays, straits and so on from Marine Areas), joined with " · " (for example "Ténéré · Sahara · Algeria", "Mount Fuji · Honshu · Japan", "Atlantic Ocean"). The polygons are thinned with Douglas–Peucker to 0.02° (countries) to 0.05° (seas and regions) in `assets/place_names.txt` (0.94 to 1.45 MB), so near borders and coasts you may get the neighbor's name
- Added the characters of the region, country and sea names to the browser font (401 to 420 KB)

## 2.61.0 (2026-11-21)

- The panel at the lower left on the ground (below 2 km) now shows the name of the place. On Earth it is the city when you are within its urban area (7,342 cities from Natural Earth 1:10m Populated Places, Japanese names from the same data; judged by a circle of the MAX_AREAKM urban area, estimated from the population at 2,000 people per km² where it is missing). On other bodies it is the smallest IAU-named feature around you (USGS Gazetteer of Planetary Nomenclature, 8,729 features on 42 bodies, without satellite craters) and the next one at least 1.5 times larger that contains it (judged by a circle of the center and diameter and a latitude-longitude box, so the edges differ from the real shapes). The Japanese display adds the kind of feature in parentheses
- The names are in `assets/place_names.txt` (made by `tools/make_place_names.py`). The browser version fetches it after starting and rebuilds its font with the names' characters when it arrives; the browser font now includes them (307 KB to 401 KB). Latin letters beyond Latin-1 lose their diacritics, and Japanese names with characters outside Shift_JIS are replaced by the English names

## 2.60.0 (2026-11-20)

- The ripple (25 m wavelength) and dune (300 m) stripes on Mars are now drawn only where observations show dune fields. They used to be drawn everywhere the thermal inertia was moderate and the ground dark (about 65% of the surface), but moderate thermal inertia does not always mean sand; it is often indurated ground. The dune fields are the polygons of the USGS Mars Global Digital Dune Database (Hayward et al. 2007, 2010, 2012; moderate to large dune fields, about 0.7% of the surface, most of it the sand sea around the north pole), painted into the alpha channel of `assets/mars_ti.png`. In dune fields, small craters, which young active dunes lack, and boulders, which the sand covers, are no longer drawn. Small dunes and transverse aeolian ridges (TARs) missing from the database are not drawn
- `tools/make_surface_props.py` now also makes the dune fields (for the polar regions it reads only the polygon files out of multi-GB zips with range requests)
- Retook the README image of the Martian surface

## 2.59.0 (2026-11-20)

- When the Sun is low (below 20°), mountains and crater rims now cast shadows on the ground (Earth, the Moon and bodies with elevation maps: the elevations are traced 16 steps along the ground toward the Sun, up to 150 km or the length of a shadow from an 8 km mountain, and the point is shadowed where the ground rises above the ray to the Sun; the ray height includes the fall of the curved surface, and the edges are softened by the Sun's apparent radius and the height uncertainty of one elevation pixel; only direct sunlight is blocked, skylight still comes in). Computing this per pixel made drawing about twice as slow, so it is computed per vertex of the terrain grid near the ground and interpolated (16.7 to 18.6 ms per frame near the Moon's surface)

## 2.58.0 (2026-11-20)

- Near the ground the brightness is now adjusted automatically (the weaker the light falling on the ground, direct plus skylight, the brighter the ground and the ship are shown: the light to the power -0.7, at most 2.2 times, changing slowly; values above 0.75 level off smoothly so nothing blows out; the sky and haze are left as they are; since the eye also adapts to a bright sunset sky, it fades out between solar altitudes of 12° and 2° and is off at sunset; off from space and at night). Antarctic snow at midday is white and the Moon under a low Sun is easier to see
- Fixed the hues of the Mars map (the colors NASA Ames gave Viking MDIM 2.1 paint the dark sandy regions bluish gray, which made the ground look purple in the evening; the brightness stays as in the map and the hue is replaced by estimated reflectance colors by brightness: red:green:blue reflectance of 1 : 0.55 : 0.29 for bright dust and 1 : 0.73 : 0.55 for dark sand, rounded from observations; the polar caps are unchanged; USGS's Viking global color mosaic was also compared but its dark regions are even bluer)
- Retook the README images of dusk over the Pacific and the Martian daytime sky (they had been taken at the PC's current time, so the dates are now fixed), Mars, Valles Marineris, Mons Hadley, Everest, the Apollo 15 landing and Perseverance's sky crane (the fine Mars elevations had changed the craft's height so it was out of view from the old position). The shots are in tools/retake_gallery.py

## 2.57.0 (2026-11-20)

- The ground on Earth and Mars now receives light from the sky (sunlight scattered down by the atmosphere, more on surfaces facing up). The direct sunlight plus skylight with the Sun overhead is taken as white, so midday colors and brightness are unchanged, shade receives sky-colored light, and in the morning and evening the light shifts toward the sky's color as the direct sunlight weakens. Antarctic snow at midday turned from yellowish gray to nearly white, and the lee sides of dunes are no longer pitch black
- The dimming of sunlight on the ground now comes from estimated optical depths rather than the sky-color values (Earth: Rayleigh scattering plus 0.1 of aerosols, 0.15, 0.20 and 0.32 in red, green and blue, so the ground reddens a little less at dawn and dusk; Mars: dust of 0.5 in every color, scattering 0.97, 0.92 and 0.80 of the light, so the Martian ground no longer turns bluish purple from the sunlight in the evening). The sky colors are unchanged
- Retook the README images whose look changed: the Moon, the horizon from 10 km, Valles Marineris, Everest and the Apollo 15 landing

## 2.56.0 (2026-11-20)

- Near the ground, relief finer than the maps is now shaded by surface material (terrain heights and collisions are unchanged)
  - Moon: boulders 1–12 m across in proportion to the LRO Diviner rock abundance (Bandfield et al. 2011; about 18% on the rim of Tycho, typically 0.3%)
  - Mars: from the MGS TES nighttime thermal inertia (Putzig & Mellon 2007) and the map brightness, subdued small relief where there is dust, ripples (25 m wavelength) and dunes (300 m) on dark sand, and boulders on rocky ground
  - Earth: judged from the map colors, dunes (120 m and 800 m wavelength) in sand deserts, a bumpy canopy with darker hollows in forests, and wind-carved ridges (about 20 m and 5 m) on snow and ice
  - Where each material is comes from measurements (Moon, Mars) or from the colors (Earth); shapes finer than a few hundred meters are procedural, sized after real ones. The relief shows best when the Sun is low
- Added the data assets/moon_rock.png and assets/mars_ti.png and the tool that makes them, tools/make_surface_props.py (NASA PDS Geosciences Node, public domain)

## 2.55.0 (2026-11-20)

- Airless bodies now show the opposition effect (the ground brightens when the Sun is behind you because the shadows between grains are hidden; Hapke's shadow-hiding term B0 / (1 + tan(g/2) / h) with the lunar values B0 = 1 and h = 0.06 used for all bodies; unchanged at a phase angle of 45°, 1.77 times brighter at 0°)
- Earth's ice sheets, snow and sea ice and the Martian polar caps get forward scattering that brightens them when you look toward the Sun at a low angle, plus a sheen from the smooth surface (ice is judged from the white color of the map; on Mars only poleward of latitude 60°)
- The Martian polar caps no longer get small procedural craters (the cap surfaces are young and have hardly any; the large craters in the elevation data remain)

## 2.54.2 (2026-11-20)

- Fixed the Apollo command module after service module jettison, and under its drogue parachutes, being drawn as the Huygens descent module (since 2.42.0)

## 2.54.1 (2026-11-19)

- Fixed the ship sometimes being pushed up by tens of meters right after warping to a probe on the ground (such as Perseverance), which moved the probe off the center of the screen (the fine terrain where you arrive is now loaded before probes are placed back on the terrain)

## 2.54.0 (2026-11-19)

- The globe minimap now shows day and night (the Sun's altitude at each point is found from the Sun's direction and the night side is darkened; on Earth the twilight down to a solar altitude of -6° is blended)
- The globe minimap now shows where you are heading (the points below you over the next 3 hours at your current velocity, including the body's rotation, up to the edge of the visible side; in gravity mode the coasting path under that body's gravity alone; a cross where you would hit the ground; future thrust is not included; hidden while you are stopped within 100 km of the ground and turning with it)

## 2.53.0 (2026-11-19)

- Flying near the surface of a body with a map (up to an altitude of 10% of its radius) now shows a globe minimap with a dot at your position below the top-left panel (an orthographic view centered on your position with north up, slightly see-through). It appears for Earth, the Moon, Mars, Mercury, Ceres, Vesta, Pluto, Charon, Titan, the moons of Jupiter and Saturn and others (not for Jupiter and Saturn, which have no surface, nor Venus and Iapetus, which have no visible-light map). Earth's oceans are painted from the land and sea data. It is hidden in photo mode and on voyages, and placed clear of the left buttons with touch controls

## 2.52.0 (2026-11-19)

- Maps and terrain on oblate bodies were shifted in latitude. Maps and elevation data were looked up at a latitude halfway between the direction from the center and the map's latitude, shifting Earth's surface poleward by about 0.09° at mid-latitudes (about 10 km; the summit of Mt. Fuji was about 10 km north) and Jupiter's and Saturn's by about 2–3°. Maps are now looked up in each body's latitude convention (geodetic for Earth, planetocentric for the other maps, per the Saturn map's label and the description of the Jupiter map PIA07782), in the terrain, shading, altitude and collision calculations and the fine elevation windows alike
- Earth's displayed latitude (the position at the lower left, share links and bookmarks, the ground view) and the places that turn a latitude into a position (going to a city, `--at`, eclipse locations) now use geodetic latitude too (before, they used the latitude of the direction from the center, showing N35.2° at the summit of Mt. Fuji)

## 2.51.2 (2026-11-19)

- `tools/run_checks.py` now checks the browser version's shader: the vertex shader must call the procedural relief `bumpAt` from one place only (writing it in several places, as in 2.51.0, kept the browser from finishing the shader translation, so it never started). The 2.51.0 shader counts 8 places and fails. The app behaves the same as 2.51.1

## 2.51.1 (2026-11-19)

- The browser version of 2.51.0 froze on the "Loading" screen in some environments. Computing the terrain vertices' relief from 8 lattice points at 2 levels wrote the heavy relief calculation 16 times into the shader, which apparently made it too large for the browser to finish translating (Chrome and Edge on Windows translate WebGL to Direct3D; it did not reproduce in headless Chrome on this PC). The calculation now appears once and runs in a loop. It looks the same as 2.51.0

## 2.51.0 (2026-11-18)

- The procedural relief (craters and slopes) added to the terrain shape in 2.49.0 no longer ripples at its edges in flight (it stood out, for example, on the crater to the right as the Apollo 16 ascent stage leaves the Moon). The terrain grid's vertices slide over the ground with the camera, so computing the relief directly at the vertices caught and missed relief close to the vertex spacing, making edges jagged along the triangles and changing their shape from frame to frame. The relief is now computed at 3D lattice points fixed to the ground (spaced at a power of two times 20 m, no closer than the vertex spacing, blended smoothly with the next level) and interpolated, the same idea as the downscaled elevation images. The relief that takes shape is about as fine as before. Altitude and collisions interpolate the same way at the finest level (20 m). Earth's slopes work the same way. Near the surface of the Moon and Mars, a frame takes about 1.5 to 2 ms longer in the native version on this PC (Earth is about the same)

## 2.50.0 (2026-11-18)

- The planet and moon maps were rebuilt to reduce the square mosaic seen up close from orbit (it stood out on the walls of Valles Marineris on Mars). The USGS map service picks the nearest pixels when asked for the target size, which makes the maps jagged, so `tools/make_planet_maps.py` now fetches them at 4 times the size and averages only the imaged pixels down. Color maps are stored as JPEG without chroma subsampling (color edges no longer come in 2-pixel steps). The maps are as detailed as before (about 5.2 km per pixel on Mars), and `assets/maps.bin` went from about 23.3 MB to about 23.0 MB. On Mars, the bluish-white pixels in the source data now show as well
- When a map pixel covers more than a screen pixel, the map color is now read with cubic (Catmull-Rom) interpolation (bilinear interpolation bends the brightness slope at pixel edges and looks square)

## 2.49.0 (2026-11-18)

- Relief finer than the elevation data now goes into the shape of the terrain, not just its shading (the Moon, Mercury, Mars, Venus, Ceres, Vesta, Pluto, Charon and Titan). The parts of the procedural craters and slopes of the surface shading that are finer than the data are added (the lunar maria have fewer craters and are flat, and Titan's lakes and seas are flat; they do not match the real terrain). Altitude and collisions are measured from the same shape. The shape is detailed down to the spacing of the terrain grid's vertices, so kilometer-sized craters take shape near the camera (within about 10 km)
- The Moon and Mars also use fine elevations around the camera near the surface: LOLA at 16 pixels per degree for the Moon (about 1.9 km, up from about 5.3 km; `assets/moon_detail.bin`, about 18 MB) and MOLA at 16 pixels per degree for Mars (about 3.7 km, up from about 15 km; `assets/mars_detail.bin`, about 15 MB), made by `tools/make_body_detail.py` (16-bit values stored as differences from a prediction from neighboring pixels, then compressed). The browser version loads them in the background after startup
- The window of fine elevations is now moved under the ship at the start of every frame instead of when drawing (a scene placed near the surface by a share link measures altitude and collisions from the drawn terrain from the start)
- README images: Mons Hadley on the Moon and Valles Marineris were retaken, and the Everest massif and the Alps seen from orbit were added

## 2.48.0 (2026-11-18)

- Mountains on Earth now stand out as 3D relief near the surface. Land elevations are kept at the 1 arc-minute resolution of NOAA ETOPO 2022 (about 1.85 km, up from about 10 km; `assets/earth_detail.bin`, about 17 MB, made by `tools/make_earth_detail.py`), and only an area about 3,800 km across centered under the camera is unpacked and used for the terrain and its shading. In the data, Mount Fuji rises from about 1,730 m to about 3,360 m and Everest from about 6,560 m to about 8,210 m, so their shapes can be seen from the ground and from low altitude. The shading of mountain ranges seen from space is finer too
- Slopes finer than Earth's 1 arc-minute data are added procedurally according to the steepness of the terrain (rugged on steep mountains, gentle on plains; they do not match the real terrain). The terrain shape, the shading and the altitude and collision calculations all use the same values
- In the browser version, Earth's fine elevations are loaded in the background after startup (the amount needed to start is unchanged)

## 2.47.0 (2026-11-17)

- The asset tools (Earth, Earth's seasons and clouds, the Moon, the Milky Way, and the planet and moon maps) gained `--hq` to make a high-resolution set: 8192×4096 for the Earth and Moon colors and the Mercury and Mars maps, 4096×2048 for the Moon's elevations, MOLA at 16 pixels per degree for Mars, and so on (never finer than the source data). Maps larger than the 4096 pixels the USGS map service returns at once are fetched in tiles. The CMake option `EMBED_ASSET_DIR` builds with another folder of embedded data, such as the high-resolution set. The released builds keep the current resolution (a high-resolution build is about 178 MB with about 1.2 GB of textures)
- The relief shading of the Earth and the Moon now reads the size of the elevation image from the image instead of assuming it (no visible change)

## 2.46.0 (2026-11-16)

- Fixed Perseverance and Opportunity staying at their landing sites instead of driving in 2.45.0 (their table names in the asset file were too long to be read). The data check (--check-assets) now also confirms that all lander tables were read
- Rover tracks: with orbit lines on (O key), the path the target rover drove is drawn 3 m above the ground (bright where it has already driven, dim ahead)
- The info card (I key) now shows a lander's landing time, the sols since landing for Mars landers, and the distance driven for rovers (the length through the recorded points, not counting airbag bounces). Opportunity comes to 45.24 km (NASA's figure is 45.16 km)

## 2.45.0 (2026-11-16)

- Fixed a sphere about 1.5 m across that was drawn near landers in addition to their models (since Huygens in 2.42.0)
- The lander descent paths and rover drives moved from the source code into an asset file (assets/landers.bin, about 370 KB). Nothing looks different; the browser version loads it at startup
- The README gallery gained Perseverance lowering its rover on the sky crane and Spirit coming down on its airbags

## 2.44.0 (2026-11-16)

- Four more Mars landers: Spirit (4 January 2004) and Opportunity (25 January 2004) on airbags, and Phoenix (25 May 2008) and InSight (26 November 2018) on legs and engines, come down from atmospheric entry along NAIF's reconstructed descent trajectories. The landing points match the official coordinates. The "spacecraft events" page of the event list gained their four landings
- Their shape changes with time: for Spirit and Opportunity the capsule, the parachute, the lander hanging 20 m below on its bridle, the airbags and the rover; for Phoenix and InSight the capsule, the parachute, the lander under engine power and the lander with its solar arrays open. Parachute and separation times come from where the acceleration along the trajectory changes; heat shield separation is put 15-20 seconds after the parachute (approximate)
- Estimated or left out: the simplified shapes, the parachute sizes and the airbag bounces (the airbags move from the first impact to where they stopped over 10 minutes). After stopping only the rover is drawn (not the lander platform). Spirit's and Opportunity's trajectories use an altitude reference about 2 km off from the map, so they are brought to the ground from 10 km up
- Rover drives: Curiosity, Perseverance, Spirit and Opportunity now move along NAIF's records of their positions (Curiosity about 35.5 km up to 15 November 2026, Perseverance about 41.6 km up to 28 October, Spirit up to March 2010 and Opportunity up to June 2018). The rovers face the way they last drove and stay at their last position after the records end
- The rotation periods of Mercury, Venus, Jupiter, Ceres, Vesta and Pluto are now the IAU values. The rounded values had let their orientations drift (by now Vesta 94°, Ceres 10°, Jupiter 5.7°, Pluto 2°, Venus 0.4°, Mercury 0.15°)
- The eight README images from the first version (Earth by day and night, the Moon, constellation lines, Halley's Comet, the solar and lunar eclipses and Saturn) were retaken with the current version; the lunar eclipse is now the next total one (31 December 2028)

## 2.43.0 (2026-11-16)

- Mars landers' descents: Curiosity (6 August 2012) and Perseverance (18 February 2021) are now spacecraft. From about 9 minutes before entering the atmosphere they come down over Mars along the descent trajectories reconstructed by NASA's EDL teams (NAIF SPKs), and after landing they stay put until the day they first drove (22 August 2012, 4 March 2021; later traverses are not included). The landing points match the official coordinates
- Their shape changes with time: the entry capsule (4.5 m across), the parachute, after heat shield separation, the descent stage with the rover, the rover lowered on the sky crane (about 7.1 m below) and the landed rover. Perseverance's times are from the table of Karlgaard et al. (MEDLI2 reconstruction), the lowering from the SPK notes, and Curiosity's parachute and backshell separation from where the acceleration along its trajectory changes
- The "spacecraft events" page of the event list gained "Curiosity lands on Mars" and "Perseverance lands on Mars". They show the craft up close from beside its direction of travel and descend with it, from 1 minute before entry
- Estimated or left out: the simplified shapes, the parachute's inflated diameter of 16 m and 40 m lines, and Curiosity's heat shield separation (24 seconds after the parachute). The descent stage flying off after landing and the cruise stage before entry are not drawn
- Huygens now also flies the three weeks from its release from Cassini on 25 December 2004 to entry, on the JPL Horizons trajectory (which includes the prediction as of 6 January 2005). It is 43 km from the reconstructed path at entry, so the two are joined over the last hour
- The "On Earth" search tab gained Selk crater on Titan (Dragonfly's destination; launch planned for July 2028 and arrival in 2034). Dragonfly itself is not drawn, since no trajectory data is available
- Mars's rotation period is now the IAU value (1.0259567565 days). The rounded value let its orientation drift by about 0.4° a year, about 11° by now (places on the map stay put; what changes is where it is day at a given time)
- README gallery tidied: two images of the old-style Jupiter and a near-duplicate Saturn image were removed, the info card image was retaken, and Huygens under its parachute was added

## 2.42.0 (2026-11-16)

- Titan's lakes and seas: the seas and lakes filled with liquid (methane and ethane) in the north and south polar regions are now drawn. Their extent is the "seas" and "liquid-filled lakes" of the polar geomorphologic maps of Birch et al. (2017) (Birch and Hayes, CC BY 4.0), 1.08% of Titan's surface (matching the published value of about 1.1%). The liquid is flat and dark and reflects more of the sky the more obliquely it is seen (Fresnel reflection with liquid methane's refractive index of about 1.29)
- Estimated: the orientation of the lake maps' projection (the data does not describe it, so it was fitted to the dark seas in Cassini's near-infrared map) and the liquid levels (each connected body is set to the median of the coarsely interpolated elevations)
- Huygens descent: the Huygens probe is now a spacecraft. From entering the atmosphere at 09:05:53 UTC on 14 January 2005 to landing at 11:38:11 it descends over Titan along the trajectory reconstructed by the Huygens DTWG (Kazeminejad, Atkinson et al., NASA PDS), and stays on the ground after landing. Its shape changes with time (with its front shield, under the main parachute from 09:10:23, under the stabilizer parachute from 09:25:21, and landed; times from Lebreton et al. 2005)
- The "spacecraft events" page of the event list gained "Huygens lands on Titan". It shows the descending probe up close from the side, 10 minutes before landing (the camera descends with it)
- Estimated or left out: the parachute diameters (main 8.3 m, stabilizer 3.0 m) and line lengths, and the 30 seconds before the front shield is released (not drawn separately). The three weeks from release from Cassini to entry are not drawn. The entry and descent reconstructions differ by about 4 km where they meet and are blended over 60 seconds. The trajectory's landing point (10.251° S) is about 14 km from the one in the places list (10.573° S)
- Below Venus's clouds and Titan's haze, your ship and spacecraft are no longer lit by direct sunlight but by the same diffuse sky light as the ground (they used to get the same white light as above the clouds)
- Warping to a spacecraft on the ground now puts you obliquely above it
- The map data the browser version loads later (maps.bin) stays at 23.3 MB (with the extent of Titan's lakes added)

## 2.41.0 (2026-11-15)

- Titan surface: Titan is now a rocky body too, and its familiar haze look is drawn as a haze layer 150 km above the ground (it looks the same from outside). Inside the haze (50-150 km) is fog; below it the ground shows through the hazy nitrogen air, and standing on the ground gives an orange sky
- Titan's elevations are the global topography of Corlies et al. (2017) from Cassini radar (altimetry, SAR topography and stereo; CC0, 4 pixels per degree, −1.5 to +1.1 km). About 9% of the surface was measured; the rest is interpolated. The light and dark of the ground come from Cassini's near-infrared (0.94 µm) global map (PIA19658), not visible-light brightness
- Estimated: haze top 150 km and base 50 km, the light (9% at the surface, 25% at the haze base, not counting the dimness of sunlight so far from the Sun), the light color (much less blue), Rayleigh scattering of the air (a green 1/e length of about 19 km at the surface, where the air is about 4.4 times as dense as Earth's), and scattering by haze particles (1/e about 7 km inside the haze, about 100 km below it)
- Venus and Titan now share the same rendering (a table of per-body values)
- The "On Earth" search tab gained the landing sites of ten Venus landers (Venera 7-14, Vega 1 and 2, with landing dates) and the Huygens landing site on Titan (14 January 2005). Coordinates are from Wikipedia's list of landings and its Huygens article; Venera 8-10 are only known to within about 150 km, and some articles give Vega 1 as 8.05° N, 176.89° E
- The README gallery gained the surface of Venus below its clouds, Titan below its haze, Vesta's real shape and Occator crater on Ceres
- The map data the browser version loads later (maps.bin) grew from 22.1 MB to 23.3 MB

## 2.40.0 (2026-11-15)

- Browser version: when drawing is heavy, the 3D resolution is lowered automatically. When the interval between the browser's screen updates exceeds 28 ms (about 36 fps) it drops by 10% at a time (down to 0.5x and 360 pixels of 3D height); if that does not help (the load is on the CPU) it goes back. It recovers when there is headroom, and the FPS readout shows the resolution while it is lowered. In Chrome on this PC, looking straight down at Earth went from 6.3 to 49 fps and at Mars from 10.5 to 49 fps (60-80% resolution)
- Venus surface: Venus is now a rocky body, and its familiar cloud look is drawn as a cloud layer 70 km above the ground. Below the cloud tops you come down onto terrain from the Magellan altimeter elevations (Ford, Pettengill et al.; −3.7 to +10.6 km, shrunk to about 18.6 km spacing). The roughly 8% that was not measured is an estimated height joined smoothly from the surroundings
- The view aims to be realistic: inside the cloud layer (48-70 km) is white fog; below the clouds the sky is a uniform overcast with no stars. The ground fades into orange-brown haze in the thick CO2 air within a few km, and the surface cannot be seen from high up. The ground is basalt gray (the radar images are not visible colors, so they are not used) with almost no craters
- Estimated: the light relative to sunlight above the clouds (3.5% at the surface, 15% at the cloud base), the displayed brightness (as for eyes adapted to the dark: the ratio is square-rooted and doubled; the real view is darker), the light color (much less blue at the surface), the haze 1/e lengths (at the surface red 2.2 km, green 0.95 km, blue 0.43 km, scaled from Earth's air by density and the stronger scattering of CO2), a 1/e length of about 0.7 km inside the clouds, and cloud tops at 70 km and base at 48 km
- Venus now uses the IAU prime meridian (W0 = 160.20°), so the elevations sit at the right longitudes (the cloud pattern turns too). Constellation names and similar labels are hidden below the clouds, and standing on the ground shows the compass directions
- The map data the browser version loads later (maps.bin) grew from 19.4 MB to 22.1 MB

## 2.39.0 (2026-11-15)

- Mercury, Ceres, Vesta, Pluto and Charon now also draw their elevation data as true-height (1x) 3D terrain within 8 body radii, like Earth, the Moon and Mars. Altitude and surface collisions are measured from the terrain. Vesta gets its lumpy shape with the Rheasilvia basin. The maps and elevations agree in longitude (offset 0°, checked by correlating elevation slopes with the map patterns)
- The data are USGS Astrogeology global elevation models: Mercury MESSENGER (665 m spacing, Becker et al.), Ceres Dawn (137 m, Preusker et al., DLR), Vesta Dawn (93 m, DLR), Pluto and Charon New Horizons (300 m). The simulator shrinks them to 2048 × 1024 for Mercury and Pluto and 1024 × 512 for Ceres, Vesta and Charon (about 2 to 7.5 km spacing). Relief finer than that is flat
- Pluto and Charon only have data for the hemisphere New Horizons saw up close (about 46%); the rest is an estimated height joined smoothly from the surrounding values
- Vesta and Charon have large relief (−23 to +21 km and −14 to +7 km from the ellipsoid), so a format storing heights in 1 m steps was added
- The map images of Vesta and Ceres are corrected for the latitude shift when they are wrapped onto the flattened ellipsoid (up to about 7° on Vesta). Bright areas such as Occator crater on Ceres change shape slightly
- Terrain heights grow smoothly from zero to full size between 6 and 8 radii, so the shape does not jump when the sphere is replaced
- Relief shading from map elevations assumed Mars's 1440 × 720 elevation image size; it now uses the actual size
- The map data the browser version loads later (maps.bin) grew from 12.6 MB to 19.4 MB

## 2.38.2 (2026-11-15)

- Distant relief no longer ripples as much when flying fast just above the surface. The thinning of the far terrain mesh in 2.38.1 made the ring spacing coarser than the elevation data (about 34 km at 1 km altitude on the Moon, where a LOLA pixel is about 5.3 km), so the mesh vertices, which move with the camera, kept catching and missing the peaks in between
- The ring spacing is now never wider than half an elevation pixel, and the mesh has 240 rings instead of 120. Heights are read from data smoothed to the actual vertex spacing. At 1 km altitude on the Moon, the frame-to-frame wobble of the distant ridge line per 0.5 km of travel, measured against a reference drawn with a fine mesh, went from 1.07 to 0.57 pixels (some remains). The browser version runs as fast as 2.38.1

## 2.38.1 (2026-11-15)

- The browser version is much faster near the surfaces of Earth and Mars (Chrome on this PC, looking at the horizon: Earth 8 → 60 fps, Mars 5.5 → 60 fps; looking straight down: Earth 2.8 → 6.4 fps, Mars 2.9 → 10.5 fps)
- Terrain mesh: the ring spacing is recomputed every frame and thinned so rings are never closer than 32 pixels on screen. Rings near the point below the camera whose vertices crowd together around the circle are thinned too. The mesh went from 240 × 256 to 120 × 128. While the terrain is drawn, the sphere beyond it is not drawn (it is always behind the horizon)
- Earth surface color: the sea ice, city lights, cloud wisps and land patterns are skipped where they have no effect. Mars: the procedural surface is no longer computed where the map covers it. The look is unchanged
- Looking straight down at the Moon is still slower in Chrome than without terrain (in the desktop version the difference is about 10%)

## 2.38.0 (2026-11-15)

- Surface heights on Earth, the Moon and Mars: within 8 body radii the elevation data is drawn as real 3D terrain at its true height (1x). Mountains and valleys that were only shading before now rise above the horizon. A mesh centered below the camera reaches past the horizon; beyond it the old sphere is drawn
- The altitude readout and surface collisions are measured from the terrain. The Apollo lunar modules and the descent stages left on the Moon also sit on the terrain (the recorded paths come down onto the Moon's mean radius, so below 15 km they are lifted smoothly by the terrain height; the vehicle attitude still follows the velocity of the path before the lift)
- The data is the same as before: Earth ETOPO (about 9.8 km spacing), Moon LOLA (about 5.3 km), Mars MOLA (about 14.8 km). Relief finer than that is flat, and no procedural detail is added to the shape. Earth's oceans sit at sea level. The shading exaggeration (Earth 2.5x, Moon 1.5x) is unchanged
- The README screenshots are grouped by topic, with new shots of Mons Hadley on the Moon, the inside of Valles Marineris and Apollo 15 (undocking, landing, deep-space EVA, splashdown). The old low-flight Moon shot with the outdated display was removed

## 2.37.14 (2026-11-14)

- Apollo program: the deep-space EVAs Apollo 15-17 made on the way back to Earth are shown. The hatch opens and the command module pilot moves along the service module's handrails to the scientific instrument bay, stands in the foot restraint and brings back the cassettes one by one, while another crew member stands in the hatch. The view is from the side; during the EVA time runs at most 30 times real time and slows further as the hatch opens and closes and as the pilot goes out and comes back in
- Times are from the records. Apollo 15: hatch open 242:04:25, closed 242:25:15 (Apollo Flight Journal). Apollo 16: hatch unlatched 218:47:06, back inside 219:18:40, closed 219:46:50 (Apollo Flight Journal, actual GET). Apollo 17: hatch open 255:00:39, back inside 255:47:23, closed 255:49:11 (air-to-ground transcript, original GET; Schmitt stood in the hatch, per the Mission Report)
- Estimated: the hatch position (facing the same way as the bay) and size (0.74 x 0.86 m), the hinge side and the 90 degree opening, the flat door, the handrail route and body poses, the figure (about 1.9 m tall, no backpack), and the times of stretches the records give no time for (including when Apollo 16's hatch opened)
- Not drawn: the attitude maneuver for the EVA and Apollo 16's MEED experiment attitude, the umbilical, the TV pole and camera, the cassettes themselves, the bag Apollo 16 threw out, and arm and leg motion

## 2.37.13 (2026-11-14)

- Apollo program: in the separation from the S-IVB scenes (Apollo 8 and 10-17), the camera no longer zooms out instantly at separation. Before separation the camera is close in on the middle of the stack, but after separation it aimed at a point 12 m behind the S-IVB's base instead of 12 m in front of it, so the aim point jumped 24 m and the framed size jumped from 44 m to 68 m. The view now continues unchanged through separation

## 2.37.12 (2026-11-14)

- Apollo program: the scenes now show the scientific instrument module bay door that Apollo 15, 16 and 17 jettisoned from the service module on the way to the Moon. Neither the door nor the open bay after jettison was drawn before. The door is 5 ft wide and 9.5 ft long (1.5 × 2.9 m) and weighs 170 lb (Apollo 15 Flight Journal). It is jettisoned at 74:06:47.1 on Apollo 15, 69:59:01 on Apollo 16 and 81:32:40 on Apollo 17. Explosive cord pushes it straight out from the side of the service module, at "approximately 7 ft/s" (2.13 m/s) on Apollo 15, as the ground announced beforehand, and at the planned 13.7 ft/s (4.18 m/s) from the press kits on Apollo 16 and 17. It tumbles about its long axis at 12 rpm (the Apollo 17 crew's "1 revolution per 5 seconds"). The command and service module and the door are seen from the side around the jettison, and the view returns to normal by the time they are 50-150 m apart. The door is drawn for 30 minutes after jettison. After jettison the open bay (a dark panel with instrument boxes) is drawn on the command and service module and on the service module jettisoned before the return to Earth
  - Estimates and omissions: all the speeds are pre-flight values, and no measured values were found. The bay is assumed to be opposite the high-gain antenna, and its position along the service module and the instrument shapes are estimates. Apollo 15 and 16 use Apollo 17's spin rate, and the spin axis and the push direction are estimates. The jettison attitude and the turn to it (Apollo 16 records only the times of the turn and the turn back) are not modeled, and the coast attitude is kept. Not modeled: the debris that left with the door, the command and service module's own motion from the jettison, the motion from the difference in lunar gravity (a few m over 30 minutes) and the door's path after 30 minutes

## 2.37.11 (2026-11-13)

- Apollo program: the scenes now show the subsatellite that Apollo 15 and 16 released from the service module's scientific instrument module bay in lunar orbit. It was not drawn before. The subsatellite is a hexagonal prism (31 in long, 14 in across, 78.5 lb) with three 5 ft booms and a magnetometer (NASA photo S71-39481 caption, Apollo 15 mission report). It is released at 222:39:29 on Apollo 15 and 196:02:09 on Apollo 16 (each mission report). The command and service module turns over 4 minutes to point the bay perpendicular to the orbit plane (on Apollo 16 from 195:27:28, Flight Journal), holds 5 minutes and turns back to its usual attitude over 4 minutes. The subsatellite is pushed out of the orbit plane at 1.22 m/s (4 ft/s) and drifts away by the relative motion equations for a lunar orbit (Clohessy-Wiltshire). It leaves spinning at 140 rpm, which drops to 12 rpm when the booms deploy. Both craft are seen from the side around the release, and the view returns to normal by the time they are 30-80 m apart. Time slows to real time around the turns and the release
  - Estimates and omissions: the bay is assumed to be opposite the high-gain antenna, and the point where the subsatellite emerges is estimated from the bay's dimensions. The release direction is assumed to be the ecliptic-north side of the orbit normal, and the spin axis to be the release direction. The booms are assumed to deploy after 3 seconds. The start of the turn on Apollo 15 (30 minutes before) and the lengths of the turn, the hold and the turn back are estimates. The sizes of the top antenna and the magnetometer and the shape of the stowed booms are estimates, and the colors are brightened to be visible. The subsatellite is drawn for 10 minutes after release (about 700 m) and its own orbit after that is not drawn. Not modeled: the wobble of about 10° the Apollo 15 crew saw, the bay door and the subsatellite's container

## 2.37.10 (2026-11-12)

- Apollo program: the scenes now show the ascent stage jettison in lunar orbit (Apollo 10, 11, 12, 14, 15, 16 and 17). Before, the ascent stage stayed on the command module's docking port after jettison for 5-20 minutes, neither pushed nor turning, before moving onto its own path. From 10 minutes before jettison the docked pair turns over 4 minutes to point the ascent stage straight away from the Moon (recorded for Apollo 10 and 15). After jettison the ascent stage drifts away by the relative motion equations for a lunar orbit (Clohessy-Wiltshire), and both craft are seen from the side until they are apart. The separation speed is the ground's "about 2 feet per second" (0.61 m/s) on Apollo 11, and on Apollo 10 5 ft/s (1.52 m/s), when tunnel pressure blew the lunar module hatch open (mission report). The command module holds for 5 minutes (the time to the separation burn on Apollo 12, 14 and 15) and turns back to its usual attitude over 4 minutes. The ascent stage holds its attitude and moves to its usual attitude over 10 minutes from 15 minutes after jettison. Time slows to real time around the turns and the jettison
  - Estimates and omissions: the jettison attitude on Apollo 11, 12, 14, 16 and 17 is assumed to be straight up. The start of the turn (10 minutes before), its length (4 minutes) and the length of the turn back (4 minutes) are estimates. Missions without a record use Apollo 11's separation speed. The difference from the relative motion equations is removed between 15 and 25 minutes after jettison, returning to the trajectory records. Not modeled: the Apollo 16 ascent stage failing to hold attitude and tumbling after jettison, the docking parts leaving with the ascent stage, and the command module's own motion from the jettison (about 0.1 m/s)
- Apollo program: the Apollo 12 ascent stage jettison time is corrected to 147:59:31.6 (the previous 148:04:30.9 was the command module's separation burn; mission report)

## 2.37.9 (2026-11-12)

- Apollo program: the scenes now show the service module being jettisoned before the return to Earth (Apollo 8 and 10-17). Before, only the followed craft switched to the command module and the service module vanished on the spot. About 10 minutes before separation the spacecraft turns over 4 minutes to the separation attitude, heat shield forward and yawed 45° left (each mission report and the Apollo Flight Journal), and both modules are seen from the side around separation. The service module flies from the trajectory's position and velocity at separation under Earth's gravity, pushed away by its four -X jets (100 lbf each), and starts spinning from its roll jets. On Apollo 8-12 the -X jets fire until the propellant runs out (300 s) and the roll jets fire for 5.5 s, giving 15 rpm; from Apollo 14 on the roll jets fire for 2 s and the -X jets for 25 s. Service module masses are from each mission report (derived from the mass tables for Apollo 8 and 10). After separation the command module turns back to the entry attitude over 7 minutes
  - Apollo 13 has two separations: at 138:01:48 the service module is jettisoned from the command module docked with the lunar module (0.58 m/s, from the lunar module burns in the mission report), and at 141:30 tunnel pressure pushes the lunar module away (0.667 m/s between the two). The lunar module keeps its attitude at jettison (attitude hold)
  - Estimates and omissions: the start and length of the turn and the length of the turn back are Apollo 10's recorded values, used for every mission. The spin rate on missions with the 2 s roll firing is scaled from 15 rpm (estimate). Not modeled: the propellant mass loss, the gravity difference between the two modules, the early service modules tumbling from propellant slosh and separating slowly (on Apollo 11 the crew saw it pass nearby 5 minutes later), the command module separation springs and air drag. The Apollo 13 docked pair keeps its coast attitude, and the damaged service module panel is not drawn
- Apollo program: the command module no longer jumps 5.25 m at separation (the shape's origin moves from the middle of the service module to the command module; it is shifted forward by that much and slides back to the trajectory point slowly)
- Apollo program: when the view moved into or out of the side view of two craft between nearly opposite directions (such as from looking at Earth), the picture rolled up to 10° in one frame partway. The directions are now joined smoothly on the sphere (now at most 0.71° per frame)

## 2.37.8 (2026-11-11)

- Apollo program: the scenes now show the lunar module undocking in lunar orbit and the ascent stage docking (Apollo 10, 11, 12, 14, 15, 16 and 17). Before, only the followed craft switched: the lunar module left the command module's nose abruptly, and the ascent stage ran into the command module at about 7 m/s without braking (on Apollo 11 it was 14.4 km away at 127:41 against the recorded 2.8 km). Both craft are now seen from the side around undocking and docking, and the followed craft switches during that view. Time slows to real time at undocking and contact
  - Undocking: the lunar module with its legs deployed backs away from the docking port, turns and moves off. The gear deployment and undocking times come from each mission report and the Apollo Flight Journal. The turn times are recorded for Apollo 10, 11, 12 and 15, and set 60 seconds after undocking for Apollo 14, 16 and 17 (estimate)
  - Docking: the ascent stage closes in, stationkeeps, lines up and makes contact. Apollo 10, 11, 12, 15 and 16 pass through the recorded distances at their times (for example, 2.78 km at 127:41:21 and 12.2 m at 127:52:05 on Apollo 11). No approach record was found for Apollo 14 and 17, which use the procedure's values (stationkeeping at 12.2 m, contact at 3 cm/s). The start of stationkeeping and the line-up turn for Apollo 10 and 12 are estimated from the air-to-ground transcripts, the Apollo 16 stationkeeping distance is assumed to be 40 ft, and the Apollo 15 gear deployment time is the Flight Journal's planned time. On Apollo 11 the crew's range calls disagree, so contact and docking are both placed at the recorded docking time (128:03:00)
  - The inspection turns after undocking are not drawn. After undocking, Apollo 14-17 separate as the trajectory records have them (1.5-2.9 m/s)
- Apollo program: after the legs are deployed in lunar orbit, the docked shape now shows the lunar module with its legs deployed
- Apollo program: in Apollo scenes, time no longer speeds up by more than 4 times per second (in scene 19 of Apollo 15 and 16 it jumped from 53× to 812× when stationkeeping began)

## 2.37.7 (2026-11-11)

- Apollo program: fixed the camera and spacecraft motion between the lunar module extraction and arrival at the Moon (Apollo 8 and 10-17)
  - After extraction, when the view returned from the side view of both craft to following the spacecraft, the spacecraft turned 34-50° in one frame (the orientation blend switched to turning the other way round partway). It now turns smoothly (at most 3.3° per frame)
  - The picture rolled 80-180° during the coast (the top of the screen was set apart from the spacecraft's orientation, pointing away from the reference body, Earth or the Moon). Like the spacecraft's orientation, it now moves gradually from pointing away from the nearby body to ecliptic north between 20,000 and 40,000 km from it
  - The camera jumped 100-270 m in one frame on the return. The view now returns as the two craft separate, and time slows enough that the return does not jump between frames (now at most about 8 m per frame)
  - Time now slows to real time around the start and end of each burn of the followed craft. Before, time stayed fast and the spacecraft spun abruptly while turning before a burn
- Apollo program: the camera direction no longer changes 98° at once on reaching Earth orbit (where the launch record ends); it now turns over 10 seconds on either side. The 8.5° jump at the start of the powered descent to the lunar surface is smoothed the same way
- Apollo program: fixed the camera starting abruptly at the beginning of some scenes (Apollo 12 scene 6, Apollo 14 scene 5, Apollo 16 scene 5) and the spacecraft orientation jumping in one frame (54° in Apollo 10 scene 18, 35° in Apollo 11 scene 8)

## 2.37.6 (2026-11-10)

- Apollo program: the scenes now show the first stage, the interstage ring and the second stage separating. Before, the spacecraft's shape just changed and the spent stage vanished on the spot. The spent stages fly from the trajectory's position and velocity at separation under Earth's gravity, slowed by their retro rockets, and fall away behind (first stage: 8 × 88,600 lbf for 0.666 s, 4 on Apollo 15; second stage: 4 × 34,810 lbf for 1.52 s; masses from the Apollo 11 flight evaluation report). The interstage ring is cast off 30 seconds after first stage separation (each flight evaluation report). Around each separation the camera shows both from the side and moves in on the vehicle as the stage recedes. Air drag and tumbling are not modeled. The launch escape tower still vanishes when jettisoned: no record was found of how its thrust was offset, and flown straight ahead it would hit the second stage
- Apollo program: the Saturn V now has the interstage ring between the first and second stages (5.5 m) and the conical interstage between the second and third stages (5.6 m)
- Apollo program: the vehicle no longer jumps 47.9 m (first stage) and 36.0 m (second stage) at separation (the shape's origin moved from the bottom of the lowest stage to the bottom of the next; the vehicle is shifted forward by that much and slides back to the trajectory point slowly)

## 2.37.5 (2026-11-10)

- Apollo program: the scenes now show the command module separating from the S-IVB, turning around, docking with the lunar module and pulling it out (Apollo 8 and 10-17). Before, the S-IVB vanished at separation and the lunar module suddenly appeared on the command module's nose at docking. The command module moves forward, the four adapter panels fall outward and fly off, and the lunar module with its legs folded appears on top of the S-IVB. The command module turns 180°, comes back, docks and backs away from the S-IVB with the lunar module. The separation speed, distance, turning rate, contact and ejection speeds and times come from each mission report and the Apollo Flight Journal (the checklist's planned values where none were found). Apollo 14 follows the contacts and retries before docking on the sixth attempt, when the latches finally caught. Apollo 8 carried a ballast test article (LTA-B) instead of a lunar module and did not dock; the ballast is not drawn, as no record of its shape was found. The S-IVB is drawn, with both craft seen from the side, until it starts turning or firing on its own (no record of its motion after that), and time slows to real time at docking and extraction
- Apollo program: the lunar module's legs stay folded until they were deployed in lunar orbit (the Apollo 11 mission report places the deployment in the lunar module activation before undocking). Apollo 13's lunar module, which never reached that step, keeps them folded after it is cast off
- Apollo program: Apollo 16 and 17 switched to the docked shape at the time of extraction (3:59:15 and 4:45:02); they now switch at docking (3:15:23 and 3:57:03). Apollo 10 switched to the docked shape at separation; it now switches at 3:17:03
- Apollo program: the camera no longer shakes for about a second when the view switches from the lunar module on the surface to the command module in orbit (such as the command module plane changes of Apollo 12 and 14-17). The near-ground view was being blended into the view of the craft in orbit, and it took a horizontal direction from a view looking straight down at the Moon

## 2.37.4 (2026-11-07)

- Apollo program: in lunar orbit, the lunar module marker no longer circles the command module after docking, and the lunar module no longer passes back and forth through the command module just after undocking. The points of the two spacecraft's trajectories were thinned out separately, so even while they followed the same path they were 1-13 m apart from interpolation errors. Where they follow the same path or one branches off from the other, both now keep the same points (`tools/make_apollo_assets.py`, `assets/apollo.bin`). The 28 m jump of Apollo 13's lunar module at jettison is gone too
- Apollo program: the lunar module shows no marker while it is joined to the command module. It was also drawn standing still at the start of its trajectory, up to 95 km ahead of the command module, for 2 minutes before undocking
- Apollo program: just after undocking and just before docking (within 100 m of each other), the lunar module is drawn moving away from or toward the docking port on the command module's nose. Before, the centers of the two coincided and the models overlapped
- The checking option `--voyage-trace` now also prints the distance to the other Apollo spacecraft

## 2.37.3 (2026-11-07)

- Apollo program: the close-up map around the Moon at the top right now shows the path as seen from the Moon. Before, it was drawn in a frame fixed to Earth in which the Moon moves too, so the lunar orbit drifted along with the Moon and looked like a spiral. The heading reads "Path seen from Moon". The Earth-centered overall map and the close-ups of probe flybys are unchanged

## 2.37.2 (2026-11-07)

- Apollo program: the camera no longer shakes from side to side every frame on the launch pad and under parachutes (the direction of travel, used while the spacecraft hardly moves horizontally, wobbled with position errors; it now uses the recorded horizontal velocity averaged over nearby times)
- Apollo program: the spacecraft no longer changes attitude in an instant in Earth orbit (it rolled 180° at the northernmost and southernmost points of each orbit), at separation from the third stage, where the reference body changes on the way back from the Moon, while the command module turns its heat shield forward (the side it turned toward flipped from frame to frame), when the drogue parachutes open, and when the lunar module ascent stage reaches orbit (it turned backwards)
- Apollo program: the view kept following the lunar module ascent stage after its record ended, until the next scene, and the camera flew hundreds of light years away (after Apollo 10 sent it into solar orbit, and after Apollo 12 and 17 crashed it on the Moon). It now follows the command module once the record ends
- The checking option `--voyage-trace` now also prints the Apollo spacecraft's nose elevation, its rotation since the previous frame and its distance from Earth

## 2.37.1 (2026-11-07)

- Markers: asteroids, spacecraft and satellites more than 1 AU away show no name or marker (the target still does), so distant small bodies no longer crowd the screen

## 2.37.0 (2026-11-07)

- Apollo program: engine burns are now drawn. The Saturn V first stage shows a bright flame that lengthens and spreads as the air thins (ignition 8.9 seconds before liftoff); the second and third stages and the engines of the command and service module and the lunar module show faint plumes in vacuum; small course corrections fire from the attitude control thrusters. The times and directions come from the burns of the trajectory computation (115 in all)
- Apollo program: during main engine burns the engine now points against the thrust, so braking burns such as lunar orbit insertion are flown backwards as they really were. The spacecraft turns during the 4 minutes before a burn and back to its direction of travel during the 4 minutes after; before entry the command module turns its heat shield forward over 3 minutes after the service module is jettisoned. Before, the spacecraft flipped around in an instant, at entry and elsewhere
- Apollo program: right after liftoff the rocket leaned more than 30° west; it now rises straight up and then pitches over toward the east. During short burns the spacecraft used to jump (far from Earth, rounding the recorded latitude and longitude to 0.01° amounts to tens of km; 520 km in 3.5 seconds on Apollo 13); the cutoff position is now computed from the ignition state
- Apollo program: fixed the camera suddenly turning by 90-180°. While looking straight down at or up from the Moon or Earth it keeps its current roll, and it moves smoothly when entering orbit, when the spacecraft's shape changes, and when switching to the view from the ground just before landing. It also keeps the Moon in view while circling it fast
- Markers: bodies more than 1 light-year away show no name or marker, except stars and the target
- Orbit lines are no longer drawn for satellites and other bodies before they exist (the ISS orbit showed in 1970)

## 2.36.0 (2026-11-06)

- Apollo program: a new "Apollo program" page in the event list (K). Follow the lunar flights Apollo 8 and 10-17 (Apollo 13 aborted its landing after an oxygen tank explosion and returned) from right beside the spacecraft, in chronological order: liftoff, arrival at the Moon, landing, moonwalks, liftoff, docking, the return and splashdown. The spacecraft's shape changes with time (Saturn V stages, the command and service module, the lunar module, the command module under parachutes), and the descent stages stay on the Moon after liftoff. Whenever the date falls within a flight, the spacecraft appear and fly as recorded even without choosing the event
- The trajectories are computed with the gravity of Earth, the Moon and the Sun from the positions and velocities in NASA's flight records (Apollo by the Numbers and each mission report) (`tools/make_apollo_assets.py`, `assets/apollo.bin`). Entry is solved from the equations of motion to match the recorded peak deceleration and the parachute time and place
- `?apollo=11` in the URL opens that flight, and `&scene=<number>` a scene

## 2.35.1 (2026-11-06)

- Spacecraft voyages: the close-up map at the top right is now drawn the same way as the full map, with the Sun at rest. It used to show the path as seen from the body, so the spacecraft's direction differed from the full map by the body's own motion (in Galileo's Earth flyby it moved right to left in the full map but bottom to top in the close-up). The body's path is drawn as a thin line and the body moves across the map

## 2.35.0 (2026-11-06)

- Browser version: the loading screen shows a logo and the title (SOLAR SYSTEM VOYAGER). The logo uses the same design as the app icon (a ringed planet and a spacecraft) and is drawn inside the page without image files, so it appears immediately

## 2.34.1 (2026-11-05)

- Browser version: page views are now counted with Cloudflare Web Analytics (no cookies; no personal information or details of what you do in the app are sent). The PC and macOS versions send nothing

## 2.34.0 (2026-11-05)

- Spacecraft voyages: 56 more cruise notes (size, mass, builder, launch vehicle and date, Cassini's 22 dives between Saturn and its rings, Philae's two bounces and more), 4 to 8 per spacecraft
- Browser version: rebuilt the Japanese font; 28 characters used by the 2.32.0 notes and elsewhere were missing and not shown
- The pre-release checks (`tools/run_checks.py`) now verify that the browser version's font has every character shown on screen

## 2.33.0 (2026-11-05)

- The display language can be set in the URL with `lang=ja` or `lang=en` (also on share links; the browser version's loading message follows it). Without it, the saved setting is used as before, or Japanese if there is none. The language given in the URL is not saved
- A link without a scene (such as just `?lang=en`) now starts from where you left off

## 2.32.1 (2026-11-04)

- Spacecraft voyages: on narrow screens such as phone browsers, the cruise notes ran off the edge of the screen as single lines; they now wrap to the width of their panel
- Spacecraft voyages: clearer wording of Rosetta's notes on its name and its hibernation

## 2.32.0 (2026-11-04)

- Spacecraft voyages: during cruise, notes about the spacecraft (its design, its goals and stories from the mission) appear one by one at the bottom left, 14 seconds each (20 spacecraft and 2 extended missions, 2 to 5 notes each)
- Spacecraft voyages: the Rosetta voyage no longer has a scene claiming its comet passes "inside the geostationary orbit" when it passes 1.4 AU from Earth; the scene now appears only for real passes inside it (Apophis)
- Saturn now has a global map from Cassini images (NASA PDS Atmospheres Node, August 2011, showing the aftermath of the great northern storm). The poles and the band from the equator to 17° S, hidden by the ring shadow, keep procedural clouds
- The README's description of surfaces now lists the five Uranian moons that got maps in 2.31.0

## 2.31.0 (2026-11-04)

- The five major moons of Uranus (Miranda, Ariel, Umbriel, Titania and Oberon) now have USGS maps from Voyager 2 images (only the imaged southern hemispheres; the northern hemispheres keep the procedural surface)
- Deimos and the nucleus of Halley's Comet now have their real shapes (Thomas's shape model from Viking Orbiter images for Deimos, Stooke's shape model from Giotto and Vega images for Halley). The radius of Halley's nucleus is now 4.6 km, that of a sphere of the same volume

## 2.30.1 (2026-11-03)

- Spacecraft voyages: when cruising toward a moon (such as Ganymede for Europa Clipper), the camera no longer sways from side to side following the moon as it circles its planet many times under fast time. It looks at the planet while that happens and turns to the moon as time slows down

## 2.30.0 (2026-11-03)

- The ESA probe Hera: from its October 2024 launch through the March 2025 Mars flyby to its arrival at Didymos on 27 October 2026, also as a spacecraft voyage (`?voyage=Hera&scene=arrive`)
- Arrival at an asteroid is now the first time within 200 km (100 radii for larger bodies); OSIRIS-APEX now arrives at Apophis on 17 May 2029
- The release build's browser check now also tries key, click and drag input and saves screenshots (actions in `tools/web_smoke.py`)

## 2.29.0 (2026-11-03)

- Spacecraft voyages: a timeline at the bottom. Click or tap a scene dot to go to that scene, or elsewhere on the bar to go to that time (hover over a dot to see its title). The mouse is no longer captured during a voyage; look around by dragging with the left button
- Spacecraft voyages: `[` and `]` choose the voyage speed: slow (about 10 minutes for the whole voyage), normal (about 4 minutes) or fast (about 1 minute)

## 2.28.3 (2026-11-03)

- Spacecraft voyages: the camera no longer snaps between scenes or whips around just after a gravity assist; it turns smoothly (with a limit on turning speed, and a continuous shift toward the sunlit limb on night-side passes)
- Spacecraft voyages: the top-right map now fades between the whole-voyage map and the close-up map
- New checking option `--voyage-trace` (prints the per-frame change in camera direction, position and field of view during a voyage)

## 2.28.2 (2026-11-03)

- Reverted the 2.28.1 change to raylib (it only changed how the app fails in rare environments that cannot open a window, which did not justify modifying an external library)
- The release build no longer launches the macOS version for screenshots (GitHub's Mac virtual machines have no GPU, so it always failed); the data check remains

## 2.28.1 (2026-11-03)

- Where an OpenGL 3.3 window cannot be created (such as Mac virtual machines without a GPU), the macOS version crashed silently; it now prints a message and exits (a fix applied to raylib 5.5)

## 2.28.0 (2026-11-03)

- Asteroid Apophis's Earth encounter on 13 April 2029: it passes 38,000 km from Earth's center, inside the geostationary orbit. Two scenes on the comets and binaries page of the event list, from space and from the ground directly below. Around the encounter it follows its JPL Horizons trajectory
- Extended-mission voyages: Hayabusa2 (from the Earth flyby that delivered its capsule to asteroid Torifune) and OSIRIS-APEX (three Earth flybys on the way to Apophis, including Apophis's own Earth encounter). URLs such as `?voyage=Hayabusa2&leg=2`
- Added the asteroids Torifune and Apophis
- The release build now opens the browser version in headless Chrome and saves its screen and console output (`tools/web_smoke.py`)
- Finer spacecraft trajectories near asteroids (thinning tolerance reduced from 0.5 km to 50 m)

## 2.27.0 (2026-11-03)

- Spacecraft voyages: near a planet or asteroid, the map at the top right switches to a close-up centered on that body
- Look around during a spacecraft voyage by dragging the mouse, with the arrow keys or by touch (the view returns to the automatic direction 3 seconds after you stop)
- Gaspra and Ida now have their real shapes instead of ellipsoids (Stooke's shape models, from Galileo images)
- Share links now include a zoomed-in view (for example Jupiter as Galileo saw it, or asteroid flybys)
- Time now stops at the edge of the supported range (3000 BC to AD 2999) with a notice instead of running past it

## 2.26.1 (2026-11-03)

- A small map at the top right during spacecraft voyages: the solar system from above with the path flown so far and ahead, the scene locations and the current position (F3 toggles it)

## 2.26.0 (2026-11-03)

- Spacecraft voyages: a new page in the event list (K) follows a spacecraft from launch to its goal (19 spacecraft). Time runs fast during cruise and drops to real time with a caption at launch, leaving Earth's sphere of influence, gravity assists, passes by asteroids and moons, and arrival. URLs such as `?voyage=BepiColombo&scene=arrive` start at that scene, and F2 during a voyage copies a link to the current scene
- Nine asteroids passed by spacecraft on their way: Gaspra and Ida (Galileo), Dinkinesh and Donaldjohanson (Lucy; Donaldjohanson with its real shape), and the Jupiter Trojans Eurybates, Polymele, Leucus, Orus and Patroclus (Lucy, planned). They are passed at the distances of the real trajectories
- Fixed spacecraft timing: JPL Horizons dynamical time was read as universal time, so every spacecraft ran about a minute late
- DART no longer disappears about 90 seconds before its impact; it now flies until it hits Dimorphos
- Removed a false event, "Europa Clipper: closest approach to Earth" 34 minutes after launch

## 2.25.2 (2026-11-02)

- Fixed small bodies with real shape models, such as Didymos, losing their near surface and showing the background when off-center on screen (ringed planets use the same calculation)

## 2.25.1 (2026-11-02)

- Fixed share links and "Resume the last session" silently opening at the current time for scenes before 1600 or after 2400 (they now accept 3000 BC to AD 2999, the same range as date entry)
- Share links and bookmarks with broken positions or orientations (non-numbers, parallel directions and so on) are ignored, and orientations are re-orthonormalized before use

## 2.25.0 (2026-11-02)

- Planet positions now use VSOP87: Mercury to Saturn within 1.5″ of JPL Horizons in 1500–2500 (previously up to 17′), and within 4.4′ over 3000 BC to AD 3000 (previously up to 22′). Orbit lines are ellipses that pass exactly through the planets
- 35 nebulae, galaxies and star clusters (the Andromeda Galaxy, the Magellanic Clouds, the Orion Nebula, the Carina Nebula, the Veil Nebula, Omega Centauri and more). Zoom in to see their shapes; their names appear with the C key labels. The Crab Nebula appears only after 1054 and keeps expanding
- The "Milky Way" setting is now "Milky Way & nebulae" (it hides the nebulae and galaxies too)

## 2.24.0 (2026-11-02)

- Sunspots wax and wane with the 11-year activity cycle and appear at lower latitudes as a cycle goes on (including the Maunder and Dalton minima)
- The history page adds the night Galileo discovered Jupiter's moons (7 January 1610, Padua), in a telescope-like 0.5° view with two moons to the east and one to the west, as he recorded
- The check script counts surface loss only while still flying just above the surface

## 2.23.0 (2026-11-01)

- Comet Shoemaker-Levy 9 hits Jupiter (July 1994): scars appear at the times and places computed from JPL Horizons' orbits of the 20 fragments and fade over months; also on the history page
- Lunar libration: the Moon's orientation follows the IAU model, so seen from Earth it nods by about ±8° in longitude and ±7° in latitude
- Near the speed of light, the colors of planets and moons also change with the Doppler effect (blue ahead, red and dark behind)
- Historic supernova values checked against the literature and corrected (the position and visibility of SN 1006, the visibility of SN 1054, the peak date of Tycho's supernova)

## 2.22.0 (2026-11-01)

- Ancient eclipse times fixed: the Moon is corrected to JPL Horizons (DE441) and ΔT now uses the expressions of NASA's eclipse catalog; solar eclipses from 763 BC to AD 2950 agree with NASA within 4 minutes and 2°
- 16 historic sky events: supernovae (1006, 1054, 1572, 1604; they shine in the sky for that time), returns of Halley's Comet (240 BC, 1066, 1301) and transits of Venus (1639, 1769, 1882)
- Halley's past returns: before 1948 the comet follows JPL Horizons' orbit for each return
- Near the speed of light, a large planet close by is distorted and shifted forward as a whole (per-vertex aberration in the shader)
- A check script for releases, `tools/run_checks.py` (data, eclipses against NASA, warps to every body, light-speed flights just above the surface)

## 2.21.2 (2026-11-01)

- Fixed the surface of Jupiter, Saturn, Uranus, Neptune and Mars sometimes vanishing when flying just above it with the light-speed engine (since 2.21.0; the near-light-speed view also shifted bodies that look large)

## 2.21.1 (2026-11-01)

- After a sudden stop near the speed of light, the crowded stars now ease away in about 1 second instead of 2

## 2.21.0 (2026-11-01)

- The Moon uses Meeus's full series (a truncated ELP-2000/82); modern solar eclipses agree with NASA's catalog within 2 minutes
- Historic eclipses: the 4th page of the event list has the Assyrian eclipse, the eclipse of Thales, the annular eclipse at the Battle of Mizushima, Columbus's lunar eclipse, Eddington's eclipse expedition and the 2009 total eclipse, taking you to the ground at the historic site; the tour adds Thales's and Eddington's eclipses
- Near the speed of light, the Sun, planets and other Solar System bodies shift forward like the stars
- 61 Cygni A and B orbit each other (Shakht et al. 2017)

## 2.20.1 (2026-11-01)

- The crowding of the stars near the speed of light (aberration) now changes gradually with speed, and after a sudden stop it eases away over about 2 seconds instead of vanishing at once

## 2.20.0 (2026-11-01)

- Dates from 3000 BC to AD 2999: outside 1800-2050 the planets use JPL's long-term elements, and further out the slowing of Earth's rotation (ΔT), the precession of its axis and long-term lunar terms are included, so ancient solar eclipses (such as Thales's) fall on the same days as in NASA's catalog. Julian calendar before 15 October 1582; press - in the date entry for BC
- Near the speed of light, the light-speed engine shows the stars and the Milky Way crowding forward (aberration), blue and bright ahead and red and dark behind (Doppler effect)
- Warping to a spacecraft shows it large in the center of a zoomed view, from a distance matched to its size
- Gravity darkening on Altair (bright white poles, darker equator)
- 40 Eridani B and C orbit each other (Mason et al. 2017)
- Lighter starry-sky updates while moving (no more re-sorting every time)

## 2.19.2 (2026-11-01)

- Fixed warping to a spacecraft that is not flying at the current date (after changing the date with it targeted) arriving where it is not; like the search, it now moves to the spacecraft's highlight first

## 2.19.1 (2026-11-01)

- Fixed the heading and roll of the compass jumping around when looking straight down or up, as right after a warp

## 2.19.0 (2026-10-31)

- Star epoch (settings): moves only the stars and the background sky up to 100,000 years into the past or future. The background stars move with the proper motions of the Hipparcos new reduction, so the Big Dipper and other constellations fall apart; the nearby stars move to that epoch too
- 12 notable stars out to about 17 light-years (Procyon A and B, 61 Cygni A and B, Ross 128, Tau Ceti, Epsilon Indi A, Teegarden's Star, 40 Eridani A, B and C, Altair) and 8 more planets (Ross 128 b, Tau Ceti g, h and f, Epsilon Indi A b, Teegarden's Star b, c and d). Altair is flattened by its fast spin. The "stars around the Sun" map now reaches 18 light-years
- Cloud bands and patchy clouds on the brown dwarfs (Luhman 16 A and B, WISE 0855−0714)
- The habitable zone (a green band) on system maps centered on a star, with distances from the center drawn true rather than projected
- Hyperdrive (8): a fictional engine for fun that covers one light-year per second

## 2.18.0 (2026-10-31)

- The background stars in 3D: the 41,000 stars have distances from the parallaxes of the Hipparcos new reduction, and away from the Sun they are drawn in the direction and brightness seen from where you are (constellation lines and star names too). From Alpha Centauri the nearer stars shift within their constellations
- "Stars around the Sun" on the system map: zooming all the way out from the Sun shows the stars within 12 light-years, seen obliquely with stems for the height above the ecliptic. Far from the Sun the map opens this way
- During an interstellar warp the distance left and how many years light would take are shown, and the info card of stars and exoplanets tells how many years ago the light you see left them
- Binary periastra: the "Comets and binary stars" page of the event list has the times when the binaries of Alpha Centauri, Sirius, Luhman 16 and BL/UV Ceti come closest
- Three new guided tour scenes: Sirius A seen from Sirius B, Alpha Centauri seen from Proxima Centauri b, and the 2035 periastron of Alpha Centauri
- The ground of Proxima Centauri b (the "Surface" search tab, formerly "On Earth"): the red star hangs still in the sky. The panel notes that the surface is an artist's impression
- Large starspots on red dwarfs, flares on the flare stars (Proxima Centauri, UV and BL Ceti, Wolf 359, Ross 154; up to about 3 magnitudes brighter for a few minutes, more often than in reality), and a smooth surface with an intense blue-white glow for the white dwarf Sirius B
- Fixed a crash when the window cannot be created, for example without a display (it now exits with a message)

## 2.17.0 (2026-10-31)

- Nine planets of other stars (Proxima Centauri b and d, Barnard's Star b to e, Lalande 21185 b and c, Epsilon Eridani b) orbit at their current positions from the NASA Exoplanet Archive orbital elements, lit by their own star. Estimated orbital tilts, masses, radii and surfaces are marked on the info card, which also shows the equilibrium temperature. They are in the "Stars" tab of the search and on the system map centered on their star

## 2.16.0 (2026-10-31)

- The 15 stars and brown dwarfs within about 10 light-years of the Sun (Alpha Centauri A and B, Proxima Centauri, Barnard's Star, Luhman 16 A and B, WISE 0855−0714, Wolf 359, Lalande 21185, Sirius A and B, BL Ceti and UV Ceti, Ross 154, Epsilon Eridani) at their real positions, sizes and colors. They move with their proper motions from Gaia and other sources, and the binaries follow published orbits. From afar they are stars in the sky, up close they are glowing spheres; from Alpha Centauri the Sun is a magnitude 0.5 star in Cassiopeia. A "Stars" tab in the search, an info card with the type, spectral type, surface temperature and binary companion (estimated values are marked), and distances beyond 0.1 light-years in light-years
- Interstellar warp: warps farther than about 1,900 AU get a longer, bigger animation (the sky crowds forward and turns blue ahead and red behind, you pass through a swirling tunnel and rings of light, and a shock wave spreads on arrival), with its own sound
- Surfaces no longer jitter when drawn light-years away from the Sun (bodies are drawn relative to the reference body)
- Fixed the info card counting the planets and other bodies as moons of the Sun

## 2.15.3 (2026-10-31)

- Fixed the ship jittering in the chase view while turning far from the Solar System (around a light-year out)

## 2.15.2 (2026-10-31)

- The light-speed engine now sounds high and clear like glass instead of a low, motorbike-like growl
- The macOS version is now built on macOS 15 runners (GitHub retires macOS 14 in November 2026)

## 2.15.1 (2026-10-30)

- Not released (the macOS build runner was unavailable); its changes are in 2.15.2

## 2.15.0 (2026-10-30)

- Fix the reference frame to the ship (Shift+F / settings): you no longer move along with the nearest body and stay put relative to the Sun, so you can watch Earth leave at 30 km/s. Warping, moving to a place or an event, or the autopilot returns to automatic

## 2.14.1 (2026-10-30)

- Fixed the ground hiding the surface texture: below 2 km the area under the horizon was painted a flat color. Instead, Earth's city lights, which blur into large glowing patches up close, are now dimmed near the ground

## 2.14.0 (2026-10-30)

- Appearance: the info card and the ground panel show the magnitude, phase, apparent size and Moon age as seen from Earth (or from where you stand)
- Meteor showers: seven major showers stream meteors from their radiants across the night sky from the ground; their peaks are in the events list (choosing one takes you to the best night from Tokyo)

## 2.13.0 (2026-10-30)

- Observing from the ground: the ground below the horizon is filled in (hiding the body's image stretched up close), with the horizon, compass points, local time, the target's altitude and azimuth, and its next rise, transit and set (within a minute or two of the almanac for the Sun at Tokyo)
- Places on the Moon (Apollo 11 and 17, the lunar south pole, Chang'e 4) and on Mars (Perseverance, Curiosity, Viking 1); Earth cities show their standard time

## 2.12.0 (2026-10-30)

- Search also lists spacecraft no longer (or not yet) in flight; choosing one moves to its highlight and warps there
- Sky from the ground: the "On Earth" search tab takes you to 20 places such as Tokyo, London or the South Pole. When stopped near a surface you now turn with the body's rotation and are no longer dragged along by satellites passing overhead
- The 100,000 asteroid particles are computed and projected in a GPU shader instead of on the CPU

## 2.11.0 (2026-10-30)

- Missions in flight: BepiColombo (into Mercury orbit in November 2026), JUICE, Europa Clipper, Lucy and Psyche, on their planned Horizons trajectories, with models, events and two new tour scenes
- Find a body (/ or F4 / touch "Search"): narrow down by part of the name (kana too), then target or warp; category tabs
- Venus's clouds now circle the planet in about 4 days (super-rotation); Titan gets its detached blue upper haze

## 2.10.0 (2026-10-30)

- Rings of Uranus, Neptune and Jupiter from the radii, widths and optical depths in NASA fact sheets (Uranus's narrow rings turn with its tipped-over axis; Neptune's Adams ring has its arcs; opacity exaggerated because they are faint and dark)
- Source split: the parts of `src/main.cpp` now live in `src/app/` (no change in behavior)

## 2.9.0 (2026-10-30)

- Body info card (I key / touch "Info"): type, radius, mass, surface gravity, escape velocity, rotation and orbital periods, orbit, moons, current distances and spacecraft that flew by. Mouse inversion is now only in the settings
- Resume: the next launch starts where you quit, with "Place only (current time)", "Place and time" or "Off" in the settings
- Gamepad for every menu: the help screen (Menu) opens the map, settings, events, date entry and body info, operated with the D-pad and A / B

## 2.8.0 (2026-10-30)

- System map: probe trajectories, time controls while the map is open (pause, faster / slower, reverse) and gamepad support
- Browser version: sharp rendering on high-resolution screens (phones, Retina) following the device pixel ratio; text and HUD scale with it
- A changelog (CHANGELOG.en.md) and release notes that include the changes of each version
- Release workflow: GitHub Actions updated to the Node.js 24 versions (checkout v7, upload-artifact v7, download-artifact v8)

## 2.7.1 (2026-10-30)

- If the window cannot be created with 4x antialiasing (MSAA), the next launch starts without it (`--no-msaa` forces it)
- Exits with a message instead of crashing when OpenGL 3.3 is not available
- `--check-assets` reads all data without opening a window; the macOS release build is checked with it in CI

## 2.7.0 (2026-10-30)

- System map (F3 / touch "Map"): seen from above with logarithmic distances, centered on the Sun or a planet; click or tap to target, again to warp
- High-DPI screens: on Windows and Linux the window and HUD follow the display scale; macOS renders at Retina resolution
- macOS: data is kept once in the app's Resources folder, halving the download to about 50 MB
- Release workflow launches the Linux build and takes screenshots

## 2.6.0 (2026-10-30)

- Text size setting (Normal / Large / Extra large) that enlarges the HUD, panels, markers and touch buttons together
- Milky Way on/off in the settings
- The asteroid particles start off on the first launch

## 2.5.0 (2026-10-29)

- Browser version loads only about 8 MB before starting; maps, shapes and other large data arrive in the background
- Share links (F2 / touch "Share") with the date, place, view, target and time scale
- macOS version (universal app for Apple Silicon and Intel)

## 2.4.0 (2026-10-29)

- Releases built automatically by GitHub Actions (Windows, Linux, browser) and published to GitHub Pages
- Touch controls for phones and tablets
- A short guide on the first launch

## 2.3.0 (2026-10-29)

- ISS, Hubble and JWST
- Gravity flight mode (R): fly under the gravity of the planets and moons, with the predicted orbit, periapsis and apoapsis
- Browser version (WebGL2)

## 2.2.0 (2026-10-29)

- OSIRIS-REx and DART; real shapes of Bennu, Itokawa, Didymos, Dimorphos and Phobos
- Total and annular solar eclipses seen from the ground
- Earth's colors for each month and real clouds; Saturn's rings from the Voyager 2 profile

## 2.1.0 (2026-10-29)

- Jupiter map with the Great Red Spot at its observed longitude
- About 100,000 asteroids, Trojans and trans-Neptunian objects as points
- Settings screen (F10)

## 2.0.0 (2026-10-29)

- Real maps for 17 planets, dwarf planets and moons (Mercury, Mars with relief, Ceres, Vesta, Pluto, the Galilean moons, Saturn's moons, Triton, Charon)
- Better sunset colors

## 1.9.0 (2026-10-29)

- Atmospheric haze on Earth and Mars
- Photo mode (Z)
- Real shapes of Ryugu and Comet Churyumov-Gerasimenko

## 1.8.0 (2026-10-29)

- Daytime sky, sunrise and sunset on Earth and Mars
- Juno, Rosetta and Hayabusa2
- Guided tour (U)

## 1.7.0 (2026-10-29)

- Milky Way
- Comets Hale-Bopp and Hyakutake
- More events: transits of Mercury and Venus, conjunctions, oppositions, comets
- A model for each spacecraft

## 1.6.0 (2026-10-28)

- Voyager, Pioneer, Galileo, Cassini, New Horizons and Parker Solar Probe on their real paths, with a spacecraft events page

## 1.5.0 (2026-10-28)

- Real starry sky (Hipparcos) and constellations (C)
- Ceres, Vesta, Eris and Halley's Comet with its tails

## 1.4.0 (2026-10-28)

- Events list (K) with eclipses and shadow transits; warp to the time and place
- Set the date and time (Y)
- More accurate planet positions

## 1.3.0 (2026-10-28)

- Moons at their real positions

## 1.2.0 (2026-10-28)

- Music for each body (Holst's *The Planets* and more)

## 1.1.0 (2026-10-28)

- Real Moon surface and position, solar and lunar eclipses, ring shadows
- Quality setting (F9), bookmarks (B / N), engine and warp sounds

## 1.0.0 (2026-10-28)

- First release: the Sun, planets and major moons at true size and distance, with positions from the PC clock
- Ship with seven engines, autopilot and warp; Japanese and English
- Earth from NASA data
- Windows (7z) and Linux (.deb / .rpm) packages
