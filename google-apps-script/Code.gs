function doGet(e) {
  var sheet = SpreadsheetApp.getActiveSpreadsheet().getActiveSheet();
  var p = e.parameter;

  // Ambil waktu server Google (otomatis akurat WIB / Asia/Jakarta)
  var waktuWIB = Utilities.formatDate(new Date(), "Asia/Jakarta", "yyyy-MM-dd HH:mm:ss");

  sheet.appendRow([
    waktuWIB,
    p.lat || "",
    p.lon || "",
    p.atemp || "",   // Kolom D: Suhu atmosfer
    p.phv || "",     // Kolom E: pH
    p.wtemp || "",   // Kolom F: Suhu air
    p.hum || "",     // Kolom G: Kelembapan
    p.press || ""    // Kolom H: Tekanan atmosfer
  ]);

  return ContentService.createTextOutput("OK");
}
