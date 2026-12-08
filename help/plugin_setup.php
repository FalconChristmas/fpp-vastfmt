<p>
This plugin runs an Si4711/Si4713 FM transmitter: it broadcasts whatever audio FPP plays and
sends RDS text so radios can show the station name and the current song. Settings marked
<i>(Advanced)</i> only appear when FPP's <b>User Interface Level</b> is Advanced or higher.
Changes take effect as soon as they are saved. Changing the station or RDS text, Start at or
Stop at does not interrupt the broadcast; any other change briefly restarts the transmitter.
</p>

<h3>Hardware</h3>
<ul>
<li><b>Connection</b> &mdash; <b>USB</b> for the Vast Electronics V-FMT212R adapter, or <b>I2C</b> for
a bare Si4713 module wired to the I2C bus.</li>
<li><b>Reset GPIO</b> (I2C only) &mdash; the pin wired to the module's reset line. The module does
not answer on the I2C bus at all until this pin is driven, so a wrong pin looks exactly like
missing hardware. The list offers the pins of the board FPP is running on.</li>
</ul>

<h3>When the transmitter runs</h3>
<ul>
<li><b>Start at</b>
  <ul>
  <li><b>FPPD Start</b> &mdash; when FPP starts. The usual choice.</li>
  <li><b>Playlist Start</b> &mdash; when a playlist starts playing.</li>
  <li><b>Never - RDS Only</b> &mdash; never key the carrier; only send RDS text, to a transmitter
  that is switched on some other way.</li>
  <li><b>Never</b> &mdash; the plugin leaves the transmitter alone.</li>
  </ul></li>
<li><b>Stop at</b> &mdash; <b>Playlist Stop</b> powers the transmitter down when a playlist stops, so
listeners hear static until it starts again; <b>Never</b> keeps it on the air. Unloading the plugin
or stopping FPP powers it down too, except with <b>Never - RDS Only</b>.</li>
<li><b>Volume Change Workaround</b> (Advanced) &mdash; for a V-FMT212R whose audio drops out between
songs: nudges FPP's volume down and back up at each song change. Leave off otherwise.</li>
</ul>

<h3>FM settings</h3>
<ul>
<li><b>FM Frequency</b> &mdash; 76.00 to 108.00 MHz. Choose a channel that is clear where you are;
<a href="https://radio-locator.com/cgi-bin/vacant" target="_blank" rel="noopener noreferrer">radio-locator.com</a>
lists the vacant ones for your area.</li>
<li><b>Transmit Power</b> &mdash; 88 to 120 dB&micro;V. Above 115 the level is no longer guaranteed
accurate. Values outside the range are clamped.</li>
<li><b>Preemphasis</b> &mdash; must match the radios in your region: 75&micro;s in North America,
50&micro;s in Europe, Australia and Japan. A mismatch makes audio sound dull or harsh.</li>
<li><b>Antenna Tuning Capacitor</b> &mdash; 0 lets the chip find the antenna match itself, which is
usually right. 1 to 191 (in 0.25&nbsp;pF steps) pins the capacitor and turns the search off. If the
status panel says no match was found, use <b>Test Antenna Tuning</b> (below) and then set a value
by hand; around 50 to 80 often suits a short wire antenna.</li>
</ul>

<h3>Audio processing</h3>
<p>The chip's own processing, applied before transmission. All are Advanced settings.</p>
<ul>
<li><b>Audio Limiter</b> &mdash; stops loud passages overmodulating and distorting. Leave on unless
the source is already limited.</li>
<li><b>Audio Compression</b> &mdash; evens out loud and quiet material so the station stays at a
consistent volume.</li>
<li><b>Compression Threshold</b> &mdash; -64 to 0 dB: the level above which compression starts.
Lower values compress more.</li>
<li><b>Audio Gain</b> &mdash; 0 to 16 dB of make-up gain after compression. Raise it if the station
sounds quiet next to commercial ones; too high and it distorts.</li>
</ul>

<h3>Station Text and RDS Text</h3>
<p>
Radios show two pieces of RDS text. <b>Station Text</b> is the station name, sent 8 characters
at a time: a longer text is split into 8-character screens that the radio steps through, about
as often as <b>Station Text Screen Time</b> says. <b>RDS Text</b> (RadioText) is the longer
line, up to 64 characters, that radios scroll or show on a second line. A longer one is cut at a
word, after leaving out a <code>(...)</code> or <code>[...]</code> at the end of the song title.
</p>
<p>
Both can include details of the song that is playing, using the tokens below. They are filled in
as each song starts, and cleared when the playlist stops. When the RDS Text comes out blank, such
as <code>[{Artist} - ]{Title}</code> with nothing playing, the Station Text is sent in its place,
as one line. An RDS Text left empty stays empty.
</p>

<div class='fppTableWrapper fppTableWrapperAsTable'>
<div class='fppTableContents'>
<table class="fppTable">
<thead><tr><th>Token</th><th>Replaced by</th></tr></thead>
<tbody>
<tr><td><code>{Title}</code></td><td>The song title. A file with no title tag uses its file name, without the extension.</td></tr>
<tr><td><code>{Artist}</code></td><td>The artist.</td></tr>
<tr><td><code>{Album}</code></td><td>The album.</td></tr>
<tr><td><code>{Genre}</code></td><td>The genre.</td></tr>
<tr><td><code>{Track}</code></td><td>The track number.</td></tr>
<tr><td><code>{Length}</code></td><td>The song's length, as minutes:seconds (<code>3:05</code>).</td></tr>
</tbody>
</table>
</div>
</div>

<p>The details come from the media file's tags. A detail the file does not have is empty.</p>

<div class='fppTableWrapper fppTableWrapperAsTable'>
<div class='fppTableContents'>
<table class="fppTable">
<thead><tr><th>Write</th><th>Meaning</th></tr></thead>
<tbody>
<tr><td><code>[ ... ]</code></td><td>Optional part. It is left out when none of the tokens inside it has a value,
so the punctuation around a missing detail disappears with it. Text in brackets with no tokens
in it is shown only while a song is playing.</td></tr>
<tr><td><code>|</code></td><td>Station Text only: fill with spaces to the start of the next 8-character
screen, so a word is not split across two screens.</td></tr>
<tr><td><code>\</code></td><td>Send the next character as it is, for a literal <code>[</code>, <code>]</code>,
<code>{</code>, <code>}</code>, <code>|</code> or <code>\</code>. For example <code>\[Live\]</code> sends <code>[Live]</code>.</td></tr>
</tbody>
</table>
</div>
</div>

<h4>Examples</h4>
<p>For a song titled <i>Silent Night</i> by <i>Choir</i>, 3:05 long, and for one with only a title, <i>Jingle Bells</i>:</p>
<div class='fppTableWrapper fppTableWrapperAsTable'>
<div class='fppTableContents'>
<table class="fppTable">
<thead><tr><th>Template</th><th>Silent Night</th><th>Jingle Bells</th><th>Nothing playing</th></tr></thead>
<tbody>
<tr><td><code>[{Artist} - ]{Title}</code></td><td>Choir - Silent Night</td><td>Jingle Bells</td><td><i>(blank)</i></td></tr>
<tr><td><code>{Title}[ by {Artist}]</code></td><td>Silent Night by Choir</td><td>Jingle Bells</td><td><i>(blank)</i></td></tr>
<tr><td><code>{Title}[ ({Length})]</code></td><td>Silent Night (3:05)</td><td>Jingle Bells</td><td><i>(blank)</i></td></tr>
<tr><td><code>Merry|Christmas</code> (Station Text)</td><td colspan="3">Two screens: <code>Merry&nbsp;&nbsp;&nbsp;</code> then <code>Christma</code>, <code>s</code></td></tr>
<tr><td><code>Holiday|[{Title}]</code> (Station Text)</td><td><code>Holiday&nbsp;</code> then <code>Silent N</code>, <code>ight</code></td><td><code>Holiday&nbsp;</code> then <code>Jingle B</code>, <code>ells</code></td><td><code>Holiday&nbsp;</code></td></tr>
</tbody>
</table>
</div>
</div>

<p>
The preview under Station Text shows the screens a radio steps through while nothing is playing.
RDS has its own character set. Most accented letters are sent as they are; curly quotes and
dashes become plain ones, letters RDS lacks become <code>?</code>, and emoji and other symbols are
dropped.
</p>

<h3>Other RDS settings</h3>
<ul>
<li><b>RDS</b> &mdash; turns RDS on or off. Off leaves the audio unchanged.</li>
<li><b>Program Type</b> &mdash; the genre radios show and use for searching. North America and
Europe give the same number different names.</li>
<li><b>PI Code</b> (Advanced) &mdash; four hex digits that identify the station. Radios file what
they show under it, so use a different one from any other transmitter nearby.</li>
<li><b>After Hours Track Info</b> &mdash; while no playlist runs, fill <code>{Title}</code> and
<code>{Artist}</code> from the After Hours Music Player's stream. Only shown when that plugin is
installed.</li>
</ul>

<p>
<h3>FPP commands</h3>
<p>
The <b>VAST-FMT Station Text</b> and <b>VAST-FMT RDS Text</b> FPP commands replace either text
for a while, for example from a playlist or schedule. They take the same tokens, filled in from
the song that is playing. Run them with an empty value to go back to the configured text.
</p>

<h3>Transmitter Status</h3>
<p>
The panel at the bottom of the page shows what the chip reports: frequency, power, the antenna
capacitor it is using and whether that is a real match, and the audio input level. On the USB
adapter the device is not read while audio is playing (each read would put a short dropout in the
broadcast), so the panel keeps showing the last reading until the audio stops.
</p>
<p>
<b>Test Antenna Tuning</b> runs the chip's automatic antenna search once, reports what it picked,
and then puts your configured capacitor value back - it does not change the setting. It briefly
re-tunes the transmitter, so avoid it during a show.
</p>

<h3>Troubleshooting</h3>
<ul>
<li><b>"No part number from the transmitter"</b> in the FPP log, on I2C: the module is most likely
still held in reset. Check the <b>Reset GPIO</b> pin, and that nothing else is holding that pin -
a GPIO can only be driven by one program at a time, so a leftover <code>gpioset</code> or another
service stops FPP driving it (<code>gpioinfo | grep -i consumer</code> shows who has it). If the
pin is right and free, check the module's power and clock.</li>
<li><b>A module that answers on I2C but never powers up</b> - it shows up at its I2C address, but
the log reports no part number with the reset pin correct and free - is a dead module. The chip's
digital side can work while its core does not start. Try another module.</li>
<li><b>The module does not appear in <code>i2cdetect</code></b>: it only answers while its reset pin
is driven high, so with FPP stopped it may be invisible. That alone does not mean it is faulty.</li>
<li><b>On the USB adapter, a short gap between songs</b> is expected: the plugin pauses the USB
audio for well under a second to send the new song's RDS text, because sending it while audio
streams would put dropouts into the song.</li>
<li><b>Radios show the wrong name or mix up stations</b>: give this transmitter a different
<b>PI Code</b> from any other one nearby.</li>
</ul>
