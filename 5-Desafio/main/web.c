/******************************************************************************
* Challenge 5 - Updates with Version Detection
* Update page
*
* This code is a solution for a challenge of the course
* "Academia ESP32 Profissional" by Fábio Souza
* The course is available on https://cursos.embarcados.com.br
*
* This example code Creative Commons Attribution 4.0 International License.
* When using the code, you must keep the above copyright notice,
* this list of conditions and the following disclaimer in the source code.
* (http://creativecommons.org/licenses/by/4.0/)

* Author: Fábio Souza
* This code is for teaching purposes only.
* No warranty of any kind is provided.
*******************************************************************************/
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "esp_err.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_tls_crypto.h"
#include "sdkconfig.h"

#include "catalog.h"
#include "files.h"
#include "updater.h"
#include "version.h"
#include "web.h"

#define BODY_MAX_SIZE 192

static const char *TAG = "web";

/* The page is in the firmware, and not in the SPIFFS partition. This way, it works
 * even if an update of the files fails.
 */
extern const char index_html[] asm("_binary_index_html_start");

static char authorization[160];     // "Basic " + user:password in base64

static esp_err_t send_json(httpd_req_t *req, cJSON *json)
{
    char *text = cJSON_PrintUnformatted(json);
    cJSON_Delete(json);
    if (text == NULL) {
        return httpd_resp_send_500(req);
    }
    httpd_resp_set_type(req, "application/json");
    esp_err_t err = httpd_resp_sendstr(req, text);
    cJSON_free(text);
    return err;
}

static esp_err_t send_error(httpd_req_t *req, const char *status, const char *text)
{
    httpd_resp_set_status(req, status);
    return httpd_resp_sendstr(req, text);
}

/* GET / */
static esp_err_t page_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");   // The page can change with the firmware
    return httpd_resp_sendstr(req, index_html);
}

/* GET /api/status */
static esp_err_t status_handler(httpd_req_t *req)
{
    static const char *states[] = {
        [UPDATER_IDLE] = "idle",
        [UPDATER_RUNNING] = "running",
        [UPDATER_DONE] = "done",
        [UPDATER_FAILED] = "failed",
    };
    updater_state_t state = updater_state();
    char files_version[VERSION_SIZE] = "updating";
    if (state != UPDATER_RUNNING) {
        files_get_version(files_version, sizeof(files_version));
    }

    cJSON *json = cJSON_CreateObject();
    cJSON_AddStringToObject(json, "firmware", version_running());
    cJSON_AddStringToObject(json, "files", files_version);
    cJSON_AddStringToObject(json, "message", version_message());
    cJSON_AddStringToObject(json, "state", states[state]);
    cJSON_AddNumberToObject(json, "progress", updater_progress());
    cJSON_AddStringToObject(json, "detail", updater_message());
    return send_json(req, json);
}

/* GET /api/updates: downloads the list again each time */
static esp_err_t updates_handler(httpd_req_t *req)
{
    if (updater_state() == UPDATER_RUNNING) {
        return send_error(req, "409 Conflict", "An update is running");
    }
    if (catalog_download() < 0) {
        return send_error(req, "502 Bad Gateway", "The update server did not answer: " CONFIG_UPDATE_SERVER_URL);
    }

    cJSON *json = cJSON_CreateArray();
    const update_t *update;
    for (int i = 0; (update = catalog_get(i)) != NULL; i++) {
        cJSON *item = cJSON_CreateObject();
        cJSON_AddNumberToObject(item, "id", i);
        cJSON_AddStringToObject(item, "type", catalog_type_name(update->type));
        cJSON_AddStringToObject(item, "version", update->version);
        cJSON_AddStringToObject(item, "from", update->from);
        cJSON_AddStringToObject(item, "file", update->file);
        cJSON_AddBoolToObject(item, "available", catalog_can_install(update));
        cJSON_AddItemToArray(json, item);
    }
    return send_json(req, json);
}

/* GET /changelog */
static esp_err_t changelog_handler(httpd_req_t *req)
{
    FILE *file = updater_state() == UPDATER_RUNNING ? NULL : fopen(FILES_CHANGELOG, "r");
    if (file == NULL) {
        return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "No changelog");
    }

    char buffer[256];
    size_t count;
    esp_err_t err = ESP_OK;
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    while (err == ESP_OK && (count = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        err = httpd_resp_send_chunk(req, buffer, count);
    }
    fclose(file);
    return err == ESP_OK ? httpd_resp_send_chunk(req, NULL, 0) : err;
}

static bool is_authorized(httpd_req_t *req)
{
    char value[sizeof(authorization)];
    return httpd_req_get_hdr_value_str(req, "Authorization", value, sizeof(value)) == ESP_OK
           && strcmp(value, authorization) == 0;
}

/* POST /api/update: {"id": 0, "file": "firmware-1.1.0.bin"} */
static esp_err_t update_handler(httpd_req_t *req)
{
    if (!is_authorized(req)) {
        httpd_resp_set_hdr(req, "WWW-Authenticate", "Basic realm=\"Update\"");   // The browser asks for the password
        return send_error(req, "401 Unauthorized", "Wrong user or password");
    }

    char body[BODY_MAX_SIZE + 1];
    size_t received = 0;
    if (req->content_len > BODY_MAX_SIZE) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Too long");
    }
    while (received < req->content_len) {   // The body can arrive in parts
        int count = httpd_req_recv(req, body + received, req->content_len - received);
        if (count <= 0) {
            return ESP_FAIL;
        }
        received += count;
    }
    body[received] = '\0';

    /* The file is also compared: another browser may have changed the list */
    cJSON *json = cJSON_Parse(body);
    const cJSON *id = cJSON_GetObjectItem(json, "id");
    const char *file = cJSON_GetStringValue(cJSON_GetObjectItem(json, "file"));
    const update_t *update = cJSON_IsNumber(id) ? catalog_get(id->valueint) : NULL;
    bool valid = update != NULL && file != NULL && strcmp(update->file, file) == 0 && catalog_can_install(update);
    cJSON_Delete(json);
    if (!valid) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Update not available. Refresh the list");
    }

    if (updater_start(update) != ESP_OK) {
        return send_error(req, "409 Conflict", "Another update is running");
    }
    return httpd_resp_sendstr(req, "OK");
}

static void init_authorization(void)
{
    const char *credentials = CONFIG_UPDATE_USER ":" CONFIG_UPDATE_PASSWORD;
    size_t length = 0;
    strcpy(authorization, "Basic ");
    int result = esp_crypto_base64_encode((unsigned char *)authorization + 6, sizeof(authorization) - 6, &length,
                                          (const unsigned char *)credentials, strlen(credentials));
    if (result != 0) {
        ESP_LOGE(TAG, "User and password are too long: change them in menuconfig");
        abort();
    }
}

void web_start(void)
{
    static const httpd_uri_t uris[] = {
        { .uri = "/",            .method = HTTP_GET,  .handler = page_handler },
        { .uri = "/api/status",  .method = HTTP_GET,  .handler = status_handler },
        { .uri = "/api/updates", .method = HTTP_GET,  .handler = updates_handler },
        { .uri = "/changelog",   .method = HTTP_GET,  .handler = changelog_handler },
        { .uri = "/api/update",  .method = HTTP_POST, .handler = update_handler },
    };

    init_authorization();

    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192;               // This task also downloads the list of updates
    ESP_ERROR_CHECK(httpd_start(&server, &config));
    for (int i = 0; i < sizeof(uris) / sizeof(uris[0]); i++) {
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &uris[i]));
    }
}
