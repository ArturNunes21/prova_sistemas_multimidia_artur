#include <gst/gst.h>
#include <glib-unix.h>
#include <signal.h>

static GMainLoop *loop;
static GstElement *pipeline;
static gboolean encerrando = FALSE;

static gboolean ao_interromper(gpointer dados) {
    if (encerrando) {
        g_main_loop_quit(loop);
        return G_SOURCE_REMOVE;
    }
    encerrando = TRUE;
    g_print("Encerrando transmissao...\n");
    gst_element_send_event(pipeline, gst_event_new_eos());
    return G_SOURCE_CONTINUE;
}

static gboolean bus_call(GstBus *bus, GstMessage *msg, gpointer dados) {
    switch (GST_MESSAGE_TYPE(msg)) {
    case GST_MESSAGE_ERROR: {
        GError *erro;
        gst_message_parse_error(msg, &erro, NULL);
        g_printerr("Erro: %s\n", erro->message);
        g_error_free(erro);
        g_main_loop_quit(loop);
        break;
    }
    case GST_MESSAGE_EOS:
        g_print("Arquivo finalizado.\n");
        g_main_loop_quit(loop);
        break;
    default:
        break;
    }
    return TRUE;
}

int main(int argc, char *argv[]) {
    gst_init(&argc, &argv);

    const char *ip = argc > 1 ? argv[1] : "127.0.0.1";
    const char *porta = argc > 2 ? argv[2] : "5000";
    const char *arquivo = argc > 3 ? argv[3] : "gravacao.mkv";

    gchar *descricao = g_strdup_printf(
        "videotestsrc is-live=true pattern=ball ! "
        "video/x-raw,width=640,height=480,framerate=30/1 ! "
        "videoconvert ! x264enc tune=zerolatency speed-preset=ultrafast key-int-max=30 ! "
        "tee name=t "
        "t. ! queue ! h264parse config-interval=-1 ! mpegtsmux alignment=7 ! "
        "udpsink host=%s port=%s "
        "t. ! queue ! h264parse ! matroskamux ! filesink location=%s",
        ip, porta, arquivo);

    GError *erro = NULL;
    pipeline = gst_parse_launch(descricao, &erro);
    g_free(descricao);
    if (!pipeline) {
        g_printerr("Erro ao criar pipeline: %s\n", erro->message);
        g_error_free(erro);
        return 1;
    }

    loop = g_main_loop_new(NULL, FALSE);
    GstBus *bus = gst_element_get_bus(pipeline);
    gst_bus_add_watch(bus, bus_call, NULL);
    gst_object_unref(bus);
    g_unix_signal_add(SIGINT, ao_interromper, NULL);
    g_unix_signal_add(SIGTERM, ao_interromper, NULL);

    g_print("Transmitindo para %s:%s e gravando em %s (Ctrl+C para parar)\n", ip, porta, arquivo);
    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    g_main_loop_run(loop);

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);
    g_main_loop_unref(loop);
    return 0;
}
