import vue from '@vitejs/plugin-vue'
import { viteSingleFile } from 'vite-plugin-singlefile'
import { defineConfig } from 'vite'

// https://vite.dev/config/
export default defineConfig({
  plugins: [
    vue(),
    viteSingleFile()
  ],
  server:{
    host: '127.0.0.1',
    port: 5443,
    strictPort: true,
    proxy:{
      '/tags': {
        target: 'http://127.0.0.1:5440'
      },
      '/videos': {
        target: 'http://127.0.0.1:5440'
      },
      '/previews': {
        target: 'http://127.0.0.1:5440'
      },
      '/notes': {
        target: 'http://127.0.0.1:5440'
      },
      '/integrations': {
        target: 'http://127.0.0.1:5440'
      },
      '/version': {
        target: 'http://127.0.0.1:5440'
      },
      '/settings': {
        target: 'http://127.0.0.1:5440'
      }
    }
  }
})
