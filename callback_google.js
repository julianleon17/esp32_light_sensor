// GET
function doGet( event ) {
  registerLog( "GET", event )
  return( createResponse( { status: "ok", mensaje: "GET recibido correctamente" } ) )
}

// POST
function doPost ( event ) {
  registerLog( "POST", event )
  return( createResponse( { status: "ok", mensaje: "POST recibido correctamente" } ) )
}

function registerLog ( method, event ) {
  const hoja = SpreadsheetApp.getActiveSpreadsheet().getActiveSheet()
  const date = new Date()
  const log = {}

  // Get params - GET
  const params = event && event.parameter ? JSON.stringify( event.parameter ) : "{}"

  // Get content - POST
  const body = event && event.postData ? event.postData.contents : "Sin contenido"
  const windows_label = ( body.windows_status ? "ABIERTAS" : "CERRADAS" )
  const day_label = ( body.day_status ? "SÍ" : "NO" )
  const light_level = body.light_level

  // log.params = params
  log.method = method
  log.fecha = date
  // log.cliente = client
  log.es_dia = day_label
  log.nivel_luz = light_level
  log.estado_ventanas = windows_label

  // Apps Script console
  console.log( log )

  // Google Sheets
  hoja.appendRow( [ date, method, params, body ] )
}

function createResponse ( datos ) {
  return(
    ContentService
      .createTextOutput( JSON.stringify( datos ) )
      .setMimeType( ContentService.MimeType.JSON )
  )
}
