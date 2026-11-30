/**
 * ============================================================================
 * ESP32 Smart Environment Logger -> Google Sheets (Google Apps Script)
 * ============================================================================
 * How to Deploy:
 *   1. Open a new Google Sheet -> Rename the first tab to "SensorLogs" (or leave default).
 *   2. Click Extensions -> Apps Script.
 *   3. Delete existing code and paste this entire file. Click Save (Ctrl+S).
 *   4. Select "testLocalAppend" in the toolbar dropdown -> Click "Run" -> Grant permissions.
 *      (Verify that a header row and a test row appear in your Google Sheet!)
 *   5. Click "Deploy" -> "New deployment" -> Select type: "Web app":
 *        - Execute as: "Me"
 *        - Who has access: "Anyone"   <-- IMPORTANT so ESP32 can access without OAuth login
 *   6. Copy the generated Web App URL (ending in /exec) into GOOGLE_SCRIPT_URL in config.h.
 * ============================================================================
 */

var SHEET_NAME = 'SensorLogs';

function doGet(e) {
  try {
    if (!e || !e.parameter) {
      return ContentService.createTextOutput('ERROR: Missing query parameters');
    }

    var sheet = getOrCreateSheet_();
    ensureHeaderRow_(sheet);

    var tz  = SpreadsheetApp.getActiveSpreadsheet().getSpreadsheetTimeZone() || 'Asia/Kuala_Lumpur';
    var now = new Date();
    var dateStr = Utilities.formatDate(now, tz, 'yyyy-MM-dd');
    var timeStr = Utilities.formatDate(now, tz, 'HH:mm:ss');

    var p       = e.parameter;
    var tempC   = parseFloatOrBlank_(p.temp);
    var humPct  = parseFloatOrBlank_(p.hum);
    var light   = parseIntOrBlank_(p.light);
    var ldrRaw  = parseIntOrBlank_(p.ldrRaw);
    var cond    = p.cond || '';
    var lamp    = p.lamp || '';
    var fan     = p.fan  || '';
    var mode    = p.mode || '';

    sheet.appendRow([
      now,
      dateStr,
      timeStr,
      tempC,
      humPct,
      light,
      ldrRaw,
      cond,
      lamp,
      fan,
      mode
    ]);

    return ContentService
      .createTextOutput('OK: Row logged at ' + dateStr + ' ' + timeStr)
      .setMimeType(ContentService.MimeType.TEXT);

  } catch (err) {
    return ContentService
      .createTextOutput('ERROR: ' + err.toString())
      .setMimeType(ContentService.MimeType.TEXT);
  }
}

function getOrCreateSheet_() {
  var ss = SpreadsheetApp.getActiveSpreadsheet();
  var sheet = ss.getSheetByName(SHEET_NAME);
  if (!sheet) {
    sheet = ss.insertSheet(SHEET_NAME);
  }
  return sheet;
}

function ensureHeaderRow_(sheet) {
  if (sheet.getLastRow() === 0) {
    var headers = [
      'Timestamp',
      'Date',
      'Time',
      'Temperature (°C)',
      'Humidity (%)',
      'Light (%)',
      'LDR Raw (0-4095)',
      'Light Condition',
      'LED Lamp Relay',
      'DC Fan Relay',
      'Control Mode'
    ];
    sheet.appendRow(headers);
    var headerRange = sheet.getRange(1, 1, 1, headers.length);
    headerRange.setFontWeight('bold');
    headerRange.setBackground('#d9ead3');
    sheet.setFrozenRows(1);
  }
}

function parseFloatOrBlank_(val) {
  if (val === undefined || val === null || val === '') return '';
  var num = parseFloat(val);
  return isNaN(num) ? val : num;
}

function parseIntOrBlank_(val) {
  if (val === undefined || val === null || val === '') return '';
  var num = parseInt(val, 10);
  return isNaN(num) ? val : num;
}

/**
 * Run this once inside Apps Script Editor to authorize permissions
 * and verify that headers + sample data write cleanly to your Sheet.
 */
function testLocalAppend() {
  var mockEvent = {
    parameter: {
      temp: '29.4',
      hum: '68.5',
      light: '32',
      ldrRaw: '2785',
      cond: 'DARK',
      lamp: 'ON',
      fan: 'OFF',
      mode: 'AUTO'
    }
  };
  var result = doGet(mockEvent);
  Logger.log(result.getContent());
}
