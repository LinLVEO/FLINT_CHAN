import { defineConfig } from 'vitepress'

export default defineConfig({
  base: '/FLINT_CHAN/',
  lang: 'zh-CN',
  title: 'FLINT · 打火石',
  description: '在 AI 时代探索新范式的语言',
  cleanUrls: true,
  themeConfig: {
    nav: [
      { text: '首页', link: '/' },
      { text: '索引', link: '/index/overview' },
      { text: '闲话', link: '/notes/ai-era' },
      { text: '技术文档', link: '/docs/' },
      { text: '迷雾海', link: 'https://github.com/LinLVEO/mistsea' }
    ],
    sidebar: {
      '/index/': [
        {
          text: '索引',
          items: [
            { text: '全景索引', link: '/index/overview' }
          ]
        }
      ],
      '/notes/': [
        {
          text: '闲话',
          items: [
            { text: 'AI 时代的新范式', link: '/notes/ai-era' },
            { text: '为什么自己写一门语言', link: '/notes/why-flint' }
          ]
        }
      ],
      '/docs/': [
        {
          text: '技术文档',
          items: [
            { text: '入口', link: '/docs/' },
            { text: '快速上手', link: '/docs/start' },
            { text: '语言参考', link: '/docs/language' },
            { text: '标准库', link: '/docs/stdlib' },
            { text: 'FLGUI', link: '/docs/flgui' },
            { text: '编译器与迷雾海', link: '/docs/architecture' }
          ]
        }
      ]
    },
    search: {
      provider: 'local',
      options: {
        translations: {
          button: { buttonText: '搜索文档', buttonAriaLabel: '搜索文档' },
          modal: {
            noResultsText: '没有找到结果',
            resetButtonTitle: '清除查询条件',
            footer: { selectText: '选择', navigateText: '切换', closeText: '关闭' }
          }
        }
      }
    },
    socialLinks: [
      { icon: 'github', link: 'https://github.com/LinLVEO/FLINT_CHAN' }
    ],
    outline: { level: [2, 3], label: '本页目录' },
    docFooter: { prev: '上一页', next: '下一页' },
    footer: {
      message: 'FLINT · 打火石 — 在 AI 时代探索新范式',
      copyright: 'MIT / CC BY 4.0'
    }
  }
})
